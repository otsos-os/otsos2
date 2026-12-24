/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/* !DEFINES!

$define %type u8 as 8 bit unsigned
$define %type u32 as 32 bit unsigned
$define %type u64 as 64 bit unsigned
$define %type s64 as 64 bit signed
$define %type int as 32 bit signed
$define %type sha256_ctx_t as struct with SHA-256 hashing state
$define %type chacha20_ctx_t as struct with ChaCha20 stream cipher state
$define %type spin_t as spin mutex with owner cpu and lock order level
$define %type rng_cpu_t as per CPU DRBG state with chacha context and counters

$define %func rdrand_available as function with args void
$define %func rdseed_available as function with args void
$define %func rdrand64 as function with args u64 *
$define %func rdseed64 as function with args u64 *
$define %func collect_raw_entropy as function with args void
$define %func entropy_pool_init as procedure with args void
$define %func entropy_pool_add as procedure with args const u8 *, u32
$define %func entropy_pool_extract as procedure with args u8 *, u32
$define %func drbg_keystream as procedure with args chacha20_ctx_t *, u8 *, u32
$define %func drbg_rekey as procedure with args chacha20_ctx_t *
$define %func drbg_reseed_root as procedure with args void
$define %func drbg_generate as procedure with args chacha20_ctx_t *, u8 *, u32
$define %func rng_seed_from_root as procedure with args u8 *, u32
$define %func rng_cpu_generate as procedure with args u8 *, u32
$define %func rng_init_locked as procedure with args void
$define %func crypto_rng_init as procedure with args void
$define %func crypto_rng_add_entropy as procedure with args const u8 *, u32
$define %func crypto_rng_bytes as function with args u8 *, u32
$define %func crypto_rng_u64 as function with args void
$define %func crypto_rng_tick as procedure with args void

*/

/* !SPACE!

$space %internal rdrand_available, rdseed_available
$space %internal rdrand64, rdseed64
$space %internal collect_raw_entropy
$space %internal entropy_pool_init, entropy_pool_add
$space %internal entropy_pool_extract
$space %internal drbg_keystream, drbg_rekey
$space %internal drbg_reseed_root, drbg_generate
$space %internal rng_seed_from_root, rng_cpu_generate
$space %internal rng_init_locked
$space %export crypto_rng_init, crypto_rng_add_entropy
$space %export crypto_rng_bytes, crypto_rng_u64
$space %export crypto_rng_tick
*/

#include <kernel/crypto/rng/rng.h>
#include <kernel/crypto/hash/sha256.h>
#include <kernel/crypto/cipher/chacha20.h>
#include <kernel/crypto/util/crypto_util.h>
#include <kernel/drivers/timer.h>
#include <kernel/event/event.h>
#include <kernel/sync/sync.h>
#include <mlibc/stdio.h>
#include <mlibc/mlibc.h>

#define ENTROPY_POOL_SIZE	256
#define DRBG_RESEED_THRESHOLD	(1 << 20)
#define MAX_ENTROPY_SAMPLES	32
#define RNG_LOCK_CHUNK		256

typedef struct rng_cpu {
	chacha20_ctx_t	ctx;
	u64		bytes_since_reseed;
	u64		generation;
	int		seeded;
} __attribute__((aligned(PCPU_CACHELINE))) rng_cpu_t;

static spin_t		g_rng_lock = SPIN_INITIALIZER("crypto_rng", LO_CRYPTO);
static spin_t		g_rng_cpu_lock[PCPU_MAX_CPUS];
static rng_cpu_t	g_rng_cpu[PCPU_MAX_CPUS];
static u8		g_pool[ENTROPY_POOL_SIZE];
static u32		g_pool_pos;
static u64		g_pool_mix_count;
static int		g_pool_initialized;
static chacha20_ctx_t	g_root_ctx;
static u64		g_root_bytes_since_reseed;
static int		g_root_seeded;
static u64		g_generation;
static int		g_rng_ready;

static void	rng_init_locked(void);

static int
rdrand_available(void)
{
	u32	eax, ebx, ecx, edx;

	eax = 1;
	__asm__ volatile("cpuid"
	    : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
	    : "a"(eax));
	return ((ecx & (1u << 30)) ? 1 : 0);
}

static int
rdseed_available(void)
{
	u32	eax, ebx, ecx, edx;

	eax = 7;
	ecx = 0;
	__asm__ volatile("cpuid"
	    : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
	    : "a"(eax), "c"(ecx));
	return ((ebx & (1u << 18)) ? 1 : 0);
}

static int
rdrand64(u64 *val)
{
	unsigned char	ok;
	int		i;

	for (i = 0; i < 8; i++) {
		__asm__ volatile("rdrand %0; setc %1"
		    : "=r"(*val), "=qm"(ok)
		    : : "cc");
		if (ok) {
			return (1);
		}
	}
	return (0);
}

static int
rdseed64(u64 *val)
{
	unsigned char	ok;
	int		i;

	for (i = 0; i < 8; i++) {
		__asm__ volatile("rdseed %0; setc %1"
		    : "=r"(*val), "=qm"(ok)
		    : : "cc");
		if (ok) {
			return (1);
		}
	}
	return (0);
}

static u64
collect_raw_entropy(void)
{
	u64	val;
	u64	tsc;
	u64	mix;

	val = 0;
	mix = 0;

	if (rdrand_available()) {
		u64	rnd;

		if (rdrand64(&rnd)) {
			mix ^= rnd;
		}
	}

	if (rdseed_available()) {
		u64	seed;

		if (rdseed64(&seed)) {
			mix ^= seed;
		}
	}

	if (timer_is_initialized()) {
		val ^= timer_get_ticks();
	}

	__asm__ volatile("rdtsc" : "=A"(tsc));
	val ^= tsc;
	val ^= (u64)(unsigned long)&val;
	val ^= mix;
	val ^= g_pool_mix_count;

	return (val);
}

static void
entropy_pool_init(void)
{
	int	i;

	crypto_secure_wipe(g_pool, ENTROPY_POOL_SIZE);
	g_pool_pos = 0;
	g_pool_mix_count = 0;

	for (i = 0; i < MAX_ENTROPY_SAMPLES; i++) {
		u64	raw;

		raw = collect_raw_entropy();
		g_pool[g_pool_pos] ^= (u8)(raw & 0xFF);
		g_pool[(g_pool_pos + 1) % ENTROPY_POOL_SIZE] ^=
		    (u8)((raw >> 8) & 0xFF);
		g_pool[(g_pool_pos + 2) % ENTROPY_POOL_SIZE] ^=
		    (u8)((raw >> 16) & 0xFF);
		g_pool[(g_pool_pos + 3) % ENTROPY_POOL_SIZE] ^=
		    (u8)((raw >> 24) & 0xFF);
		g_pool[(g_pool_pos + 4) % ENTROPY_POOL_SIZE] ^=
		    (u8)((raw >> 32) & 0xFF);
		g_pool[(g_pool_pos + 5) % ENTROPY_POOL_SIZE] ^=
		    (u8)((raw >> 40) & 0xFF);
		g_pool[(g_pool_pos + 6) % ENTROPY_POOL_SIZE] ^=
		    (u8)((raw >> 48) & 0xFF);
		g_pool[(g_pool_pos + 7) % ENTROPY_POOL_SIZE] ^=
		    (u8)((raw >> 56) & 0xFF);
		g_pool_pos += 8;
		if (g_pool_pos >= ENTROPY_POOL_SIZE) {
			g_pool_pos = 0;
		}
		g_pool_mix_count++;
	}

	g_pool_initialized = 1;
}

static void
entropy_pool_add(const u8 *data, u32 len)
{
	u32	i;

	if (!data || len == 0) {
		return;
	}

	if (!g_pool_initialized) {
		entropy_pool_init();
	}

	for (i = 0; i < len; i++) {
		g_pool[g_pool_pos] ^= data[i];
		g_pool_pos = (g_pool_pos + 1) % ENTROPY_POOL_SIZE;
		g_pool_mix_count++;
	}
}

static void
entropy_pool_extract(u8 *out, u32 len)
{
	sha256_ctx_t	ctx;
	u8		digest[SHA256_DIGEST_SIZE];
	u32		done, copy_len, i;
	u64		counter;

	if (!out || len == 0) {
		return;
	}

	counter = g_pool_mix_count;
	done = 0;

	while (done < len) {
		sha256_init(&ctx);
		sha256_update(&ctx, g_pool, ENTROPY_POOL_SIZE);
		sha256_update(&ctx, (u8 *)&counter, sizeof(counter));
		sha256_final(&ctx, digest);

		copy_len = len - done;
		if (copy_len > SHA256_DIGEST_SIZE) {
			copy_len = SHA256_DIGEST_SIZE;
		}

		memcpy(out + done, digest, copy_len);
		done += copy_len;
		counter++;

		crypto_secure_wipe(digest, sizeof(digest));
	}

	sha256_init(&ctx);
	sha256_update(&ctx, g_pool, ENTROPY_POOL_SIZE);
	sha256_update(&ctx, out, len);
	sha256_update(&ctx, (u8 *)&counter, sizeof(counter));
	sha256_final(&ctx, digest);
	for (i = 0; i < ENTROPY_POOL_SIZE / SHA256_DIGEST_SIZE; i++) {
		sha256_init(&ctx);
		sha256_update(&ctx, digest, SHA256_DIGEST_SIZE);
		sha256_update(&ctx, g_pool + i * SHA256_DIGEST_SIZE,
		    SHA256_DIGEST_SIZE);
		sha256_update(&ctx, (u8 *)&counter, sizeof(counter));
		sha256_final(&ctx, digest);
		memcpy(g_pool + i * SHA256_DIGEST_SIZE, digest,
		    SHA256_DIGEST_SIZE);
		counter++;
	}

	g_pool_pos = 0;

	crypto_secure_wipe(digest, sizeof(digest));
}

static void
drbg_keystream(chacha20_ctx_t *ctx, u8 *out, u32 len)
{
	u8	block[CHACHA20_BLOCK_SIZE];
	u32	done, copy_len;

	done = 0;
	while (done < len) {
		copy_len = len - done;
		if (copy_len > CHACHA20_BLOCK_SIZE) {
			copy_len = CHACHA20_BLOCK_SIZE;
		}
		memset(block, 0, CHACHA20_BLOCK_SIZE);
		chacha20_xor(ctx, block, block, CHACHA20_BLOCK_SIZE);
		memcpy(out + done, block, copy_len);
		done += copy_len;
	}

	crypto_secure_wipe(block, sizeof(block));
}

static void
drbg_rekey(chacha20_ctx_t *ctx)
{
	u8	seed_material[CHACHA20_KEY_SIZE + CHACHA20_NONCE_SIZE];

	drbg_keystream(ctx, seed_material, sizeof(seed_material));
	chacha20_wipe(ctx);
	chacha20_init(ctx, seed_material,
	    seed_material + CHACHA20_KEY_SIZE);
	crypto_secure_wipe(seed_material, sizeof(seed_material));
}

static void
drbg_reseed_root(void)
{
	u8	seed_material[CHACHA20_KEY_SIZE + CHACHA20_NONCE_SIZE];
	u64	raw;
	int	i;

	entropy_pool_extract(seed_material,
	    CHACHA20_KEY_SIZE + CHACHA20_NONCE_SIZE);

	raw = collect_raw_entropy();
	for (i = 0; i < 8; i++) {
		seed_material[i] ^= (u8)((raw >> (i * 8)) & 0xFF);
	}

	chacha20_wipe(&g_root_ctx);
	chacha20_init(&g_root_ctx, seed_material,
	    seed_material + CHACHA20_KEY_SIZE);

	g_root_bytes_since_reseed = 0;
	g_root_seeded = 1;
	__atomic_add_fetch(&g_generation, 1, __ATOMIC_RELEASE);

	crypto_secure_wipe(seed_material,
	    sizeof(seed_material));
}

static void
drbg_generate(chacha20_ctx_t *ctx, u8 *out, u32 len)
{
	drbg_keystream(ctx, out, len);
	drbg_rekey(ctx);
}


static void
rng_seed_from_root(u8 *seed, u32 len)
{
	if (!g_root_seeded) {
		drbg_reseed_root();
	}

	drbg_generate(&g_root_ctx, seed, len);
	g_root_bytes_since_reseed += len;
	if (g_root_bytes_since_reseed >= DRBG_RESEED_THRESHOLD) {
		drbg_reseed_root();
	}
}

static void
rng_cpu_generate(u8 *out, u32 len)
{
	u8	seed_material[CHACHA20_KEY_SIZE + CHACHA20_NONCE_SIZE];
	rng_cpu_t *cpu_state;
	u64	generation;
	int	cpu;

	cpu = (int)pcpu_current()->cpu_index;
	if (cpu < 0 || cpu >= PCPU_MAX_CPUS) {
		cpu = 0;
	}
	cpu_state = &g_rng_cpu[cpu];
	generation = __atomic_load_n(&g_generation, __ATOMIC_ACQUIRE);

	spin_lock(&g_rng_cpu_lock[cpu]);
	if (cpu_state->seeded &&
	    cpu_state->generation == generation &&
	    cpu_state->bytes_since_reseed + len <
	    DRBG_RESEED_THRESHOLD) {
		drbg_generate(&cpu_state->ctx, out, len);
		cpu_state->bytes_since_reseed += len;
		spin_unlock(&g_rng_cpu_lock[cpu]);
		return;
	}
	spin_unlock(&g_rng_cpu_lock[cpu]);

	spin_lock(&g_rng_lock);
	if (!__atomic_load_n(&g_rng_ready, __ATOMIC_ACQUIRE)) {
		rng_init_locked();
	}
	rng_seed_from_root(seed_material, sizeof(seed_material));

	spin_lock(&g_rng_cpu_lock[cpu]);
	chacha20_wipe(&cpu_state->ctx);
	chacha20_init(&cpu_state->ctx, seed_material,
	    seed_material + CHACHA20_KEY_SIZE);
	cpu_state->bytes_since_reseed = 0;
	cpu_state->generation = __atomic_load_n(&g_generation,
	    __ATOMIC_ACQUIRE);
	cpu_state->seeded = 1;
	drbg_generate(&cpu_state->ctx, out, len);
	cpu_state->bytes_since_reseed += len;
	spin_unlock(&g_rng_cpu_lock[cpu]);
	spin_unlock(&g_rng_lock);

	crypto_secure_wipe(seed_material, sizeof(seed_material));
}

static void
rng_init_locked(void)
{
	u64	raw;
	int	i;

	if (__atomic_load_n(&g_rng_ready, __ATOMIC_ACQUIRE)) {
		return;
	}

	printk("[RNG] initializing ChaCha20-DRBG...\n");

	entropy_pool_init();
	for (i = 0; i < PCPU_MAX_CPUS; i++) {
		spin_init(&g_rng_cpu_lock[i], "crypto_rng_cpu",
		    LO_CRYPTO_CPU);
	}

	for (i = 0; i < 8; i++) {
		raw = collect_raw_entropy();
		entropy_pool_add((u8 *)&raw, sizeof(raw));
	}

	g_generation = 0;
	g_root_seeded = 0;
	drbg_reseed_root();
	__atomic_store_n(&g_rng_ready, 1, __ATOMIC_RELEASE);

	printk("[RNG] CSPRNG ready (pool=%d bytes, "
	    "reseed threshold=%d bytes)\n",
	    ENTROPY_POOL_SIZE, DRBG_RESEED_THRESHOLD);
}

void
crypto_rng_init(void)
{
	if (__atomic_load_n(&g_rng_ready, __ATOMIC_ACQUIRE)) {
		return;
	}
	spin_lock(&g_rng_lock);
	rng_init_locked();
	spin_unlock(&g_rng_lock);
}

void
crypto_rng_add_entropy(const u8 *data, u32 len)
{
	if (!data || len == 0) {
		return;
	}

	spin_lock(&g_rng_lock);
	if (!__atomic_load_n(&g_rng_ready, __ATOMIC_ACQUIRE)) {
		rng_init_locked();
	}
	entropy_pool_add(data, len);
	if ((g_pool_mix_count & 0xFF) == 0) {
		drbg_reseed_root();
	}
	spin_unlock(&g_rng_lock);
}

int
crypto_rng_bytes(u8 *out, u32 len)
{
	u32	done, count;

	if (!out || len == 0) {
		return (-1);
	}

	if (!__atomic_load_n(&g_rng_ready, __ATOMIC_ACQUIRE)) {
		crypto_rng_init();
	}

	done = 0;
	while (done < len) {
		count = len - done;
		if (count > RNG_LOCK_CHUNK) {
			count = RNG_LOCK_CHUNK;
		}
		rng_cpu_generate(out + done, count);
		done += count;
	}

	return (0);
}

u64
crypto_rng_u64(void)
{
	u8	buf[8];
	u64	val;

	crypto_rng_bytes(buf, sizeof(buf));

	val = ((u64)buf[0])       | ((u64)buf[1] <<  8) |
	    ((u64)buf[2] << 16) | ((u64)buf[3] << 24) |
	    ((u64)buf[4] << 32) | ((u64)buf[5] << 40) |
	    ((u64)buf[6] << 48) | ((u64)buf[7] << 56);
	crypto_secure_wipe(buf, sizeof(buf));
	return (val);
}

void
crypto_rng_tick(void)
{
	u64	raw;

	spin_lock(&g_rng_lock);
	if (!__atomic_load_n(&g_rng_ready, __ATOMIC_ACQUIRE)) {
		spin_unlock(&g_rng_lock);
		return;
	}

	raw = collect_raw_entropy();

	g_pool[g_pool_pos] ^= (u8)(raw & 0xFF);
	g_pool[(g_pool_pos + 1) % ENTROPY_POOL_SIZE] ^=
	    (u8)((raw >> 8) & 0xFF);
	g_pool[(g_pool_pos + 2) % ENTROPY_POOL_SIZE] ^=
	    (u8)((raw >> 16) & 0xFF);
	g_pool[(g_pool_pos + 3) % ENTROPY_POOL_SIZE] ^=
	    (u8)((raw >> 24) & 0xFF);
	g_pool_pos = (g_pool_pos + 4) % ENTROPY_POOL_SIZE;
	g_pool_mix_count++;
	if ((g_pool_mix_count & 0x3FF) == 0) {
		drbg_reseed_root();
	}
	spin_unlock(&g_rng_lock);
}
