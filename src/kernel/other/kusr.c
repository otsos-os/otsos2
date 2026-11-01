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
$define %type int as 32 bit signed
$define %type char as 8 bit signed

$define %func kusr_is_authenticated as function with args void
$define %func kusr_set_authenticated as procedure with args int auth
$define %func kusr_hash_password as procedure with args const char *pass, u32
	pass_len, const u8 *salt, u32 salt_len, u32 iterations, u8 *hash_out
$define %func kusr_generate_salt as procedure with args u8 *salt, u32 len
$define %func kusr_save_credentials as function with args const char *hash_hex,
	const char *salt_hex
$define %func kusr_read_password as function with args char *buf, int max, const
	char *prompt
$define %func kusr_first_boot_setup as function with args void
$define %func kusr_init as function with args void
$define %func kusr_cm_update as function with args u32 flags

*/

/* !SPACE!

$space %export kusr_is_authenticated
$space %export kusr_set_authenticated
$space %internal kusr_hash_password
$space %internal kusr_generate_salt
$space %internal kusr_save_credentials
$space %internal kusr_read_password
$space %internal kusr_first_boot_setup
$space %export kusr_init
$space %export kusr_cm_update

*/

#include <kernel/api/errno.h>
#include <kernel/cm/cm.h>
#include <kernel/crypto/crypto.h>
#include <drm/rapi/kernel_ui.h>
#include <kernel/other/kusr.h>
#include <mlibc/mlibc.h>
#include <mlibc/stdio.h>

#define	KUSR_REG_HIVE		"SECURITY"
#define	KUSR_REG_KEY		"Kusr"
#define	KUSR_KDF_NAME		"pbkdf2-hmac-sha256"
#define	KUSR_PASS_MIN_LEN	4
#define	KUSR_SALT_LEN		PBKDF2_SALT_DEFAULT
#define	KUSR_ITERATIONS		PBKDF2_DEFAULT_ITERS
#define	KUSR_HASH_LEN		PBKDF2_DIGEST_SIZE
#define	KUSR_HASH_HEX_LEN	(KUSR_HASH_LEN * 2 + 1)
#define	KUSR_SALT_HEX_LEN	(KUSR_SALT_LEN * 2 + 1)

static int	g_kusr_authenticated;

int
kusr_is_authenticated(void)
{
	return (g_kusr_authenticated);
}

void
kusr_set_authenticated(int auth)
{
	g_kusr_authenticated = auth ? 1 : 0;
}

static void
kusr_hash_password(const char *pass, u32 pass_len, const u8 *salt, u32 salt_len,
	u32 iterations, u8 *hash_out)
{
	pbkdf2_hmac_sha256((const u8 *)pass, pass_len, salt, salt_len,
		iterations, hash_out, KUSR_HASH_LEN);
}

static void
kusr_generate_salt(u8 *salt, u32 len)
{
	crypto_rng_bytes(salt, len);
}

static int
kusr_save_credentials(const char *hash_hex, const char *salt_hex)
{
	int	ret;

	ret = cm_create_key(0, KUSR_REG_HIVE, KUSR_REG_KEY);
	if (ret != 0 && ret != -API_ERR_EXISTS) {
		return (ret);
	}
	ret = cm_set_string(0, KUSR_REG_HIVE, KUSR_REG_KEY, "PasswordHash",
		hash_hex);
	if (ret != 0) {
		return (ret);
	}
	ret = cm_set_string(0, KUSR_REG_HIVE, KUSR_REG_KEY, "PasswordSalt",
		salt_hex);
	if (ret != 0) {
		return (ret);
	}
	ret = cm_set_u32(0, KUSR_REG_HIVE, KUSR_REG_KEY, "Iterations",
		KUSR_ITERATIONS);
	if (ret != 0) {
		return (ret);
	}
	ret = cm_set_string(0, KUSR_REG_HIVE, KUSR_REG_KEY, "Kdf",
		KUSR_KDF_NAME);
	if (ret != 0) {
		return (ret);
	}
	return (cm_set_bool(0, KUSR_REG_HIVE, KUSR_REG_KEY, "Configured", 1));
}

static int
kusr_read_password(char *buf, int max, const char *prompt)
{
	if (max < 2) {
		return (-API_ERR_BAD_VALUE);
	}
	return (kernel_gui_read_password_required(buf, (u32)max, prompt));
}

static int
kusr_first_boot_setup(void)
{
	char	pass1[128], pass2[128];
	char hash_hex[KUSR_HASH_HEX_LEN], salt_hex[KUSR_SALT_HEX_LEN];
	u8 hash[KUSR_HASH_LEN], salt[KUSR_SALT_LEN];
	int	ret;

	(void)kernel_gui_status("Create administrator password",
		"Choose at least 4 characters to protect administrative "
		"actions.");
	for (;;) {
		memset(pass1, 0, sizeof(pass1));
		memset(pass2, 0, sizeof(pass2));
		memset(salt_hex, 0, sizeof(salt_hex));
		memset(hash_hex, 0, sizeof(hash_hex));
		memset(salt, 0, sizeof(salt));
		memset(hash, 0, sizeof(hash));

		ret = kusr_read_password(pass1, sizeof(pass1), "New password");
		if (ret < 0) {
			break;
		}
		if (ret < KUSR_PASS_MIN_LEN) {
			(void)kernel_gui_status("Create administrator password",
				"Use at least 4 characters. Please try again.");
			crypto_secure_wipe(pass1, sizeof(pass1));
			continue;
		}

		ret = kusr_read_password(pass2, sizeof(pass2),
			"Confirm password");
		if (ret < 0) {
			break;
		}
		if (strcmp(pass1, pass2) != 0) {
			(void)kernel_gui_status("Create administrator password",
				"The passwords do not match. Please try "
				"again.");
			crypto_secure_wipe(pass1, sizeof(pass1));
			crypto_secure_wipe(pass2, sizeof(pass2));
			continue;
		}

		kusr_generate_salt(salt, KUSR_SALT_LEN);
		kusr_hash_password(pass1, (u32)strlen(pass1), salt,
			KUSR_SALT_LEN, KUSR_ITERATIONS, hash);
		crypto_secure_wipe(pass1, sizeof(pass1));
		crypto_secure_wipe(pass2, sizeof(pass2));

		crypto_hex_encode(salt, KUSR_SALT_LEN, salt_hex);
		crypto_hex_encode(hash, KUSR_HASH_LEN, hash_hex);
		crypto_secure_wipe(salt, sizeof(salt));
		crypto_secure_wipe(hash, sizeof(hash));

		ret = kusr_save_credentials(hash_hex, salt_hex);
		crypto_secure_wipe(salt_hex, sizeof(salt_hex));
		crypto_secure_wipe(hash_hex, sizeof(hash_hex));
		if (ret != 0) {
			klog("[KUSR] failed to save registry credentials: %d\n",
				ret);
			(void)kernel_gui_status("Create administrator password",
				"The password could not be saved. "
				"Please try again.");
			continue;
		}

		g_kusr_authenticated = 1;
		(void)kernel_gui_status("Password saved",
			"Administrator access is ready.");
		printk("[KUSR] password setup complete\n");
		return (0);
	}
	crypto_secure_wipe(pass1, sizeof(pass1));
	crypto_secure_wipe(pass2, sizeof(pass2));
	crypto_secure_wipe(salt_hex, sizeof(salt_hex));
	crypto_secure_wipe(hash_hex, sizeof(hash_hex));
	crypto_secure_wipe(salt, sizeof(salt));
	crypto_secure_wipe(hash, sizeof(hash));
	g_kusr_authenticated = 0;
	(void)kernel_gui_status("Password setup incomplete",
		"Administrator access is not configured. Finish setup to "
		"enable it.");
	klog("[KUSR] password setup unavailable or cancelled: %d\n", ret);
	return (ret < 0 ? ret : -API_ERR_IO);
}

int
kusr_init(void)
{
	int	configured, ret;

	printk("[KUSR] Initializing...\n");
	crypto_rng_init();
	g_kusr_authenticated = 0;

	if (!cm_is_initialized()) {
		printk("[KUSR] registry unavailable\n");
		return (-API_ERR_NOT_FOUND);
	}
	cm_register_consumer(CM_CONSUMER_KUSR, "kusr", kusr_cm_update);

	configured = 0;
	ret = cm_get_bool(0, KUSR_REG_HIVE, KUSR_REG_KEY, "Configured",
		&configured);
	if (ret == 0 && configured) {
		printk("[KUSR] Registry credentials exist, "
		       "skipping first-boot setup\n");
		return (0);
	}

	return (kusr_first_boot_setup());
}

int
kusr_cm_update(u32 flags)
{
	int	configured, ret;

	(void)flags;
	if (!cm_is_initialized()) {
		return (-API_ERR_NOT_FOUND);
	}

	configured = 0;
	ret = cm_get_bool(0, KUSR_REG_HIVE, KUSR_REG_KEY, "Configured",
		&configured);
	if (ret != 0 || !configured) {
		g_kusr_authenticated = 0;
		printk("[KUSR] registry update: not configured\n");
		return (0);
	}

	printk("[KUSR] registry update: configured\n");
	return (0);
}
