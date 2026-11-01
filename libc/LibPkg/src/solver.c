/* !DEFINES!

$define %type solve_ref as name index reference to a package or provider
$define %type solve_clause as CNF clause with two watched literals
$define %type solve_frame as iterative backtracking decision
$define %type solve_state as solver-owned catalogue index and SAT arrays
$define %func solve_hash as function with args name
$define %func solve_grow as function with args array, capacity, need, size
$define %func solve_index_add as function with args state, name, package
$define %func solve_index as function with args state
$define %func solve_literal_key as function with args literal
$define %func solve_clause_add as function with args state, literals, count
$define %func solve_relation as function with args state, relation, arch, buffer
$define %func solve_dependencies as function with args state, package, field
$define %func solve_conflicts as function with args state, package, field
$define %func solve_exclusive as function with args state
$define %func solve_requests as function with args state, requests, count
$define %func solve_preserve as function with args state, requests, count
$define %func solve_enqueue as function with args state, literal
$define %func solve_value as function with args state, literal
$define %func solve_watch as procedure with args state, edge, literal
$define %func solve_propagate as function with args state
$define %func solve_prefer as function with args state, candidate, previous
$define %func solve_branch as function with args state
$define %func solve_search as function with args state
$define %func solve_recommends as function with args state
$define %func solve_release as procedure with args state
$define %func pkg_solve as function with args
	database, requests, count, policy, plan
$define %func pkg_plan_free as procedure with args plan

*/

/* !SPACE!

$space %internal solve_hash, solve_grow, solve_index_add, solve_index
$space %internal solve_literal_key, solve_clause_add, solve_relation
$space %internal solve_dependencies, solve_conflicts, solve_exclusive
$space %internal solve_requests, solve_preserve, solve_enqueue, solve_value
$space %internal solve_watch, solve_propagate, solve_prefer, solve_branch
$space %internal solve_search, solve_release
$space %internal solve_recommends
$space %export pkg_solve, pkg_plan_free

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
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

#include <pkg_db.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define SOLVE_NONE SIZE_MAX

struct solve_ref {
	struct pkg_slice name;
	size_t next;
	size_t package;
};

struct solve_clause {
	size_t offset;
	size_t count;
	size_t watch[2];
};

struct solve_frame {
	size_t mark;
	int32_t literal;
	int tried;
};

struct solve_state {
	const struct pkg_db *db;
	const struct pkg_solve_policy *policy;
	struct solve_ref *refs;
	struct solve_clause *clauses;
	struct solve_frame *frames;
	size_t *buckets;
	size_t *heads;
	size_t *next;
	int32_t *literals;
	int32_t *buffer;
	int32_t *trail;
	int8_t *values;
	uint8_t *upgrade;
	size_t bucket_count, ref_count, ref_capacity;
	size_t clause_count, clause_capacity;
	size_t literal_count, literal_capacity;
	size_t buffer_count, buffer_capacity;
	size_t trail_count, queue, depth, decisions;
};

static uint64_t
solve_hash(struct pkg_slice name)
{
	uint64_t hash;
	size_t i;

	hash = UINT64_C(14695981039346656037);
	for (i = 0; i < name.size; i++) {
		hash ^= (unsigned char)name.data[i];
		hash *= UINT64_C(1099511628211);
	}
	return (hash);
}

static int
solve_grow(void **array, size_t *capacity, size_t need, size_t size)
{
	void *grown;
	size_t count;

	if (need <= *capacity) {
		return (PKG_OK);
	}
	count = *capacity == 0 ? 64 : *capacity;
	while (count < need) {
		if (count > SIZE_MAX / 2) {
			return (PKG_EOVERFLOW);
		}
		count *= 2;
	}
	if (count > SIZE_MAX / size) {
		return (PKG_EOVERFLOW);
	}
	grown = realloc(*array, count * size);
	if (grown == NULL) {
		return (PKG_ENOMEM);
	}
	*array = grown;
	*capacity = count;
	return (PKG_OK);
}

static int
solve_index_add(struct solve_state *s, struct pkg_slice name, size_t package)
{
	size_t bucket;
	int ret;

	ret = solve_grow((void **)&s->refs, &s->ref_capacity, s->ref_count + 1,
			 sizeof(*s->refs));
	if (ret < 0) {
		return (ret);
	}
	bucket = solve_hash(name) & (s->bucket_count - 1);
	s->refs[s->ref_count].name = name;
	s->refs[s->ref_count].package = package;
	s->refs[s->ref_count].next = s->buckets[bucket];
	s->buckets[bucket] = s->ref_count++;
	return (PKG_OK);
}

static int
solve_index(struct solve_state *s)
{
	struct pkg_relation rel;
	struct pkg_relations cursor;
	struct pkg_slice name;
	size_t i;
	int ret;

	s->bucket_count = 64;
	while (s->bucket_count < s->db->count * 2) {
		s->bucket_count *= 2;
	}
	s->buckets = malloc(s->bucket_count * sizeof(*s->buckets));
	if (s->buckets == NULL) {
		return (PKG_ENOMEM);
	}
	for (i = 0; i < s->bucket_count; i++) {
		s->buckets[i] = SOLVE_NONE;
	}
	for (i = 0; i < s->db->count; i++) {
		name.data = pkg_package_field(&s->db->packages[i], PKG_NAME);
		name.size = strlen(name.data);
		ret = solve_index_add(s, name, i);
		if (ret < 0) {
			return (ret);
		}
		pkg_relations_init(&cursor,
				   s->db->packages[i].field[PKG_PROVIDES]);
		while ((ret = pkg_relation_next(&cursor, &rel)) == PKG_ITEM) {
			ret = solve_index_add(s, rel.name, i);
			if (ret < 0) {
				return (ret);
			}
		}
		if (ret < 0) {
			return (ret);
		}
	}
	return (PKG_OK);
}

static size_t
solve_literal_key(int32_t literal)
{
	return ((size_t)(literal < 0 ? -literal : literal) * 2 + (literal < 0));
}

static int
solve_clause_add(struct solve_state *s, const int32_t *literals, size_t count)
{
	struct solve_clause *clause;
	size_t i, j, used;
	int ret;

	/* Deduplicate providers and discard clauses true for any selection. */
	used = 0;
	ret = solve_grow((void **)&s->literals, &s->literal_capacity,
			 s->literal_count + count, sizeof(*s->literals));
	if (ret < 0) {
		return (ret);
	}
	for (i = 0; i < count; i++) {
		for (j = 0; j < used; j++) {
			if (s->literals[s->literal_count + j] == -literals[i]) {
				return (PKG_OK);
			}
			if (s->literals[s->literal_count + j] == literals[i]) {
				break;
			}
		}
		if (j == used) {
			s->literals[s->literal_count + used++] = literals[i];
		}
	}
	if (used == 0) {
		return (PKG_EDEPEND);
	}
	ret = solve_grow((void **)&s->clauses, &s->clause_capacity,
			 s->clause_count + 1, sizeof(*s->clauses));
	if (ret < 0) {
		return (ret);
	}
	clause = &s->clauses[s->clause_count++];
	clause->offset = s->literal_count;
	clause->count = used;
	clause->watch[0] = 0;
	clause->watch[1] = used > 1 ? 1 : 0;
	s->literal_count += used;
	return (PKG_OK);
}

static int
solve_relation(struct solve_state *s, const struct pkg_relation *rel,
	       const char *architecture)
{
	const struct pkg_package *package;
	struct solve_ref *ref;
	size_t i, bucket;
	int ret;

	bucket = solve_hash(rel->name) & (s->bucket_count - 1);
	for (i = s->buckets[bucket]; i != SOLVE_NONE; i = s->refs[i].next) {
		ref = &s->refs[i];
		if (ref->name.size != rel->name.size ||
		    memcmp(ref->name.data, rel->name.data, rel->name.size) !=
			0) {
			continue;
		}
		package = &s->db->packages[ref->package];
		if (package->pin_priority <= 0 &&
		    (package->flags & PKG_INSTALLED) == 0) {
			continue;
		}
		ret = pkg_package_matches(package, rel, architecture);
		if (ret < 0) {
			return (ret);
		}
		if (ret == 0) {
			continue;
		}
		ret = solve_grow((void **)&s->buffer, &s->buffer_capacity,
				 s->buffer_count + 1, sizeof(*s->buffer));
		if (ret < 0) {
			return (ret);
		}
		s->buffer[s->buffer_count++] = (int32_t)ref->package + 1;
	}
	return (PKG_OK);
}

static int
solve_dependencies(struct solve_state *s, size_t id,
		   enum pkg_metadata_field field)
{
	struct pkg_relation rel;
	struct pkg_relations cursor;
	const char *architecture;
	int ret;

	architecture =
	    pkg_package_field(&s->db->packages[id], PKG_ARCHITECTURE);
	if (strcmp(architecture, "all") == 0) {
		architecture = s->policy->architecture;
	}
	pkg_relations_init(&cursor, s->db->packages[id].field[field]);
	s->buffer_count = 1;
	s->buffer[0] = -((int32_t)id + 1);
	while ((ret = pkg_relation_next(&cursor, &rel)) == PKG_ITEM) {
		ret = solve_relation(s, &rel, architecture);
		if (ret < 0) {
			return (ret);
		}
		if (!rel.alternative) {
			ret = solve_clause_add(s, s->buffer, s->buffer_count);
			if (ret < 0) {
				return (ret);
			}
			s->buffer_count = 1;
			s->buffer[0] = -((int32_t)id + 1);
		}
	}
	return (ret < 0 ? ret : PKG_OK);
}

static int
solve_conflicts(struct solve_state *s, size_t id, enum pkg_metadata_field field)
{
	struct pkg_relation rel;
	struct pkg_relations cursor;
	int32_t pair[2];
	size_t i;
	int ret;

	pkg_relations_init(&cursor, s->db->packages[id].field[field]);
	while ((ret = pkg_relation_next(&cursor, &rel)) == PKG_ITEM) {
		s->buffer_count = 0;
		ret = solve_relation(s, &rel, s->policy->architecture);
		if (ret < 0) {
			return (ret);
		}
		for (i = 0; i < s->buffer_count; i++) {
			if (s->buffer[i] == (int32_t)id + 1) {
				continue;
			}
			pair[0] = -((int32_t)id + 1);
			pair[1] = -s->buffer[i];
			ret = solve_clause_add(s, pair, 2);
			if (ret < 0) {
				return (ret);
			}
		}
	}
	return (ret < 0 ? ret : PKG_OK);
}

static int
solve_exclusive(struct solve_state *s)
{
	struct pkg_slice name;
	const struct pkg_package *a, *b;
	int32_t pair[2];
	size_t i, j, k;
	int ret;

	for (i = 0; i < s->db->count; i++) {
		a = &s->db->packages[i];
		name.data = pkg_package_field(a, PKG_NAME);
		name.size = strlen(name.data);
		k = solve_hash(name) & (s->bucket_count - 1);
		for (j = s->buckets[k]; j != SOLVE_NONE; j = s->refs[j].next) {
			k = s->refs[j].package;
			b = &s->db->packages[k];
			if (k <= i ||
			    strcmp(name.data, pkg_package_field(b, PKG_NAME)) !=
				0) {
				continue;
			}
			if (strcmp(pkg_package_field(a, PKG_ARCHITECTURE),
				   pkg_package_field(b, PKG_ARCHITECTURE)) !=
				0 &&
			    strcmp(pkg_package_field(a, PKG_MULTI_ARCH),
				   "same") == 0 &&
			    strcmp(pkg_package_field(b, PKG_MULTI_ARCH),
				   "same") == 0 &&
			    pkg_version_compare(a->field[PKG_VERSION],
						b->field[PKG_VERSION]) == 0) {
				continue;
			}
			pair[0] = -((int32_t)i + 1);
			pair[1] = -((int32_t)k + 1);
			ret = solve_clause_add(s, pair, 2);
			if (ret < 0) {
				return (ret);
			}
		}
	}
	return (PKG_OK);
}

static int
solve_requests(struct solve_state *s, const struct pkg_request *requests,
	       size_t count)
{
	struct pkg_relation relation;
	const struct pkg_package *package;
	size_t i, j;
	int32_t literal;
	int ret;

	for (i = 0; i < count; i++) {
		if (!pkg_name_valid(requests[i].name) ||
		    (requests[i].version != NULL &&
		     !pkg_version_valid(requests[i].version))) {
			return (PKG_EINVAL);
		}
		memset(&relation, 0, sizeof(relation));
		relation.name.data = requests[i].name;
		relation.name.size = strlen(requests[i].name);
		if (requests[i].architecture != NULL) {
			relation.architecture.data = requests[i].architecture;
			relation.architecture.size =
			    strlen(requests[i].architecture);
		}
		if (requests[i].version != NULL) {
			relation.version.data = requests[i].version;
			relation.version.size = strlen(requests[i].version);
			relation.op = PKG_REL_EQ;
		}
		s->buffer_count = 0;
		ret = solve_relation(s, &relation, s->policy->architecture);
		if (ret < 0) {
			return (ret);
		}
		if (requests[i].action == PKG_REQUEST_REMOVE) {
			/* Removal requests name concrete packages. */
			for (j = 0; j < s->buffer_count; j++) {
				package = &s->db->packages[s->buffer[j] - 1];
				if (strcmp(package->field[PKG_NAME],
					   requests[i].name)) {
					continue;
				}
				literal = -s->buffer[j];
				ret = solve_clause_add(s, &literal, 1);
				if (ret < 0) {
					return (ret);
				}
			}
		} else {
			if (s->buffer_count == 0) {
				return (PKG_ENOTFOUND);
			}
			for (j = 0; j < s->buffer_count; j++) {
				s->upgrade[s->buffer[j] - 1] = 1;
			}
			ret = solve_clause_add(s, s->buffer, s->buffer_count);
			if (ret < 0) {
				return (ret);
			}
		}
	}
	return (PKG_OK);
}

static int
solve_preserve(struct solve_state *s, const struct pkg_request *requests,
	       size_t count)
{
	struct pkg_relation relation;
	const struct pkg_package *package, *candidate;
	size_t i, j, kept;
	int32_t literal;
	int ret, removed;

	for (i = 0; i < s->db->count; i++) {
		package = &s->db->packages[i];
		if ((package->flags & PKG_INSTALLED) == 0) {
			continue;
		}
		removed = 0;
		for (j = 0; j < count; j++) {
			if (requests[j].action == PKG_REQUEST_REMOVE &&
			    strcmp(requests[j].name,
				   package->field[PKG_NAME]) == 0 &&
			    (requests[j].architecture == NULL ||
			     strcmp(requests[j].architecture,
				    package->field[PKG_ARCHITECTURE]) == 0)) {
				removed = 1;
			}
		}
		if (removed) {
			if ((package->flags & PKG_HELD) != 0 ||
			    strcmp(pkg_package_field(package, PKG_ESSENTIAL),
				   "yes") == 0) {
				return (PKG_ECONFLICT);
			}
			continue;
		}
		if ((package->flags & PKG_HELD) != 0) {
			literal = (int32_t)i + 1;
			ret = solve_clause_add(s, &literal, 1);
			if (ret < 0) {
				return (ret);
			}
			continue;
		}
		memset(&relation, 0, sizeof(relation));
		relation.name.data = package->field[PKG_NAME];
		relation.name.size = strlen(relation.name.data);
		relation.architecture.data = package->field[PKG_ARCHITECTURE];
		relation.architecture.size = strlen(relation.architecture.data);
		s->buffer_count = 0;
		ret = solve_relation(s, &relation, s->policy->architecture);
		if (ret < 0) {
			return (ret);
		}
		kept = 0;
		for (j = 0; j < s->buffer_count; j++) {
			candidate = &s->db->packages[s->buffer[j] - 1];
			if (strcmp(candidate->field[PKG_NAME],
				   package->field[PKG_NAME])) {
				continue;
			}
			if (!s->policy->allow_downgrade &&
			    candidate->pin_priority <= 1000 &&
			    pkg_version_compare(candidate->field[PKG_VERSION],
						package->field[PKG_VERSION]) <
				0) {
				literal = -s->buffer[j];
				ret = solve_clause_add(s, &literal, 1);
				if (ret < 0) {
					return (ret);
				}
				continue;
			}
			s->buffer[kept++] = s->buffer[j];
		}
		if (!s->policy->allow_removal ||
		    strcmp(pkg_package_field(package, PKG_ESSENTIAL), "yes") ==
			0) {
			ret = solve_clause_add(s, s->buffer, kept);
			if (ret < 0) {
				return (ret);
			}
		}
	}
	return (PKG_OK);
}

static int
solve_value(struct solve_state *s, int32_t literal)
{
	int value;

	value = s->values[literal < 0 ? -literal : literal];
	return (literal < 0 ? -value : value);
}

static int
solve_enqueue(struct solve_state *s, int32_t literal)
{
	int32_t id;
	int value;

	value = solve_value(s, literal);
	if (value != 0) {
		return (value > 0 ? PKG_OK : PKG_EDEPEND);
	}
	id = literal < 0 ? -literal : literal;
	s->values[id] = literal < 0 ? -1 : 1;
	s->trail[s->trail_count++] = literal;
	return (PKG_OK);
}

static void
solve_watch(struct solve_state *s, size_t edge, int32_t literal)
{
	size_t key;

	key = solve_literal_key(literal);
	s->next[edge] = s->heads[key];
	s->heads[key] = edge;
}

static int
solve_propagate(struct solve_state *s)
{
	struct solve_clause *clause;
	int32_t *literals;
	size_t *link;
	size_t edge, side, other, i;
	int32_t false_literal;
	int ret;

	while (s->queue < s->trail_count) {
		false_literal = -s->trail[s->queue++];
		link = &s->heads[solve_literal_key(false_literal)];
		while (*link != SOLVE_NONE) {
			edge = *link;
			clause = &s->clauses[edge / 2];
			side = edge % 2;
			other = side ^ 1;
			literals = s->literals + clause->offset;
			if (solve_value(s, literals[clause->watch[other]]) >
			    0) {
				link = &s->next[edge];
				continue;
			}
			for (i = 0; i < clause->count; i++) {
				if (i != clause->watch[other] &&
				    solve_value(s, literals[i]) >= 0) {
					break;
				}
			}
			if (i < clause->count) {
				*link = s->next[edge];
				clause->watch[side] = i;
				solve_watch(s, edge, literals[i]);
				continue;
			}
			ret = solve_enqueue(s, literals[clause->watch[other]]);
			if (ret < 0) {
				return (ret);
			}
			link = &s->next[edge];
		}
	}
	return (PKG_OK);
}

static int
solve_prefer(struct solve_state *s, int32_t candidate, int32_t previous)
{
	const struct pkg_package *a, *b;
	int ai, bi;

	if (previous == 0) {
		return (1);
	}
	if (candidate < 0 || previous < 0) {
		return (candidate > previous);
	}
	a = &s->db->packages[candidate - 1];
	b = &s->db->packages[previous - 1];
	ai = (a->flags & PKG_INSTALLED) != 0;
	bi = (b->flags & PKG_INSTALLED) != 0;
	if (!s->upgrade[candidate - 1] && !s->upgrade[previous - 1] &&
	    ai != bi) {
		return (ai > bi);
	}
	if (a->pin_priority != b->pin_priority) {
		return (a->pin_priority > b->pin_priority);
	}
	if (strcmp(a->field[PKG_NAME], b->field[PKG_NAME]) == 0) {
		return (pkg_version_compare(a->field[PKG_VERSION],
					    b->field[PKG_VERSION]) > 0);
	}
	return (0);
}

static int32_t
solve_branch(struct solve_state *s)
{
	struct solve_clause *clause;
	size_t i, j, unresolved, minimum;
	int32_t literal, best, chosen;
	int satisfied, conditional;

	minimum = SIZE_MAX;
	chosen = 0;
	for (i = 0; i < s->clause_count; i++) {
		clause = &s->clauses[i];
		best = 0;
		unresolved = 0;
		satisfied = 0;
		conditional = 0;
		for (j = 0; j < clause->count; j++) {
			literal = s->literals[clause->offset + j];
			if (solve_value(s, literal) > 0) {
				satisfied = 1;
				break;
			}
			if (solve_value(s, literal) == 0) {
				if (literal < 0) {
					conditional = 1;
				}
				unresolved++;
				if (solve_prefer(s, literal, best)) {
					best = literal;
				}
			}
		}
		if (!satisfied && !conditional && unresolved < minimum) {
			minimum = unresolved;
			chosen = best;
		}
	}
	if (chosen == 0 && s->policy->allow_removal) {
		for (i = 0; i < s->db->count; i++) {
			if ((s->db->packages[i].flags & PKG_INSTALLED) != 0 &&
			    s->values[i + 1] == 0) {
				return ((int32_t)i + 1);
			}
		}
	}
	return (chosen);
}

/* Iterative DPLL handles dependency cycles without recursive stack growth. */
static int
solve_search(struct solve_state *s)
{
	struct solve_frame *frame;
	size_t i, keys;
	int32_t literal;
	int ret;

	free(s->heads);
	free(s->next);
	free(s->values);
	free(s->trail);
	free(s->frames);
	s->trail_count = 0;
	s->queue = 0;
	s->depth = 0;
	keys = (s->db->count + 1) * 2;
	s->heads = malloc(keys * sizeof(*s->heads));
	s->next = malloc((s->clause_count * 2 + 1) * sizeof(*s->next));
	s->values = calloc(s->db->count + 1, sizeof(*s->values));
	s->trail = malloc((s->db->count + 1) * sizeof(*s->trail));
	s->frames = malloc((s->db->count + 1) * sizeof(*s->frames));
	if (s->heads == NULL || s->next == NULL || s->values == NULL ||
	    s->trail == NULL || s->frames == NULL) {
		return (PKG_ENOMEM);
	}
	for (i = 0; i < keys; i++) {
		s->heads[i] = SOLVE_NONE;
	}
	for (i = 0; i < s->clause_count; i++) {
		s->clauses[i].watch[0] = 0;
		s->clauses[i].watch[1] = s->clauses[i].count > 1 ? 1 : 0;
		solve_watch(s, i * 2, s->literals[s->clauses[i].offset]);
		if (s->clauses[i].count > 1) {
			solve_watch(s, i * 2 + 1,
				    s->literals[s->clauses[i].offset + 1]);
		} else if (solve_enqueue(s, s->literals[s->clauses[i].offset]) <
			   0) {
			return (PKG_EDEPEND);
		}
	}
	for (;;) {
		ret = solve_propagate(s);
		if (ret == PKG_OK) {
			literal = solve_branch(s);
			if (literal == 0) {
				return (PKG_OK);
			}
			s->decisions++;
			frame = &s->frames[s->depth++];
			frame->mark = s->trail_count;
			frame->literal = literal;
			frame->tried = 0;
			ret = solve_enqueue(s, literal);
			if (ret == PKG_OK) {
				continue;
			}
		}
		while (s->depth != 0) {
			frame = &s->frames[s->depth - 1];
			while (s->trail_count > frame->mark) {
				literal = s->trail[--s->trail_count];
				s->values[literal < 0 ? -literal : literal] = 0;
			}
			s->queue = s->trail_count;
			if (!frame->tried) {
				frame->tried = 1;
				ret = solve_enqueue(s, -frame->literal);
				break;
			}
			s->depth--;
		}
		if (s->depth == 0) {
			return (PKG_EDEPEND);
		}
	}
}

/* Recommendations are preferences: a conflicting one cannot break Depends. */
static int
solve_recommends(struct solve_state *s)
{
	struct pkg_relation relation;
	struct pkg_relations cursor;
	int8_t *previous;
	uint8_t *visited;
	const char *architecture;
	size_t i, clauses, literals, count;
	int ret, progress;

	count = s->db->count;
	previous = malloc(count + 1);
	visited = calloc(count + 1, 1);
	if (previous == NULL || visited == NULL) {
		free(previous);
		free(visited);
		return (PKG_ENOMEM);
	}
	ret = PKG_OK;
	do {
		progress = 0;
		for (i = 0; i < count && ret == PKG_OK; i++) {
			if (visited[i] || s->values[i + 1] <= 0) {
				continue;
			}
			visited[i] = 1;
			progress = 1;
			architecture = pkg_package_field(&s->db->packages[i],
							 PKG_ARCHITECTURE);
			if (strcmp(architecture, "all") == 0) {
				architecture = s->policy->architecture;
			}
			pkg_relations_init(
			    &cursor, s->db->packages[i].field[PKG_RECOMMENDS]);
			s->buffer_count = 1;
			s->buffer[0] = -((int32_t)i + 1);
			while ((ret = pkg_relation_next(&cursor, &relation)) ==
			       PKG_ITEM) {
				ret =
				    solve_relation(s, &relation, architecture);
				if (ret < 0) {
					break;
				}
				if (relation.alternative) {
					continue;
				}
				if (s->buffer_count > 1) {
					memcpy(previous, s->values, count + 1);
					clauses = s->clause_count;
					literals = s->literal_count;
					ret = solve_clause_add(s, s->buffer,
							       s->buffer_count);
					if (ret == PKG_OK) {
						ret = solve_search(s);
					}
					if (ret == PKG_EDEPEND) {
						s->clause_count = clauses;
						s->literal_count = literals;
						memcpy(s->values, previous,
						       count + 1);
						ret = PKG_OK;
					}
					if (ret < 0) {
						break;
					}
				}
				s->buffer_count = 1;
				s->buffer[0] = -((int32_t)i + 1);
			}
		}
	} while (progress && ret == PKG_OK);
	free(previous);
	free(visited);
	return (ret);
}

static void
solve_release(struct solve_state *s)
{
	free(s->refs);
	free(s->clauses);
	free(s->frames);
	free(s->buckets);
	free(s->heads);
	free(s->next);
	free(s->literals);
	free(s->buffer);
	free(s->trail);
	free(s->values);
	free(s->upgrade);
}

int
pkg_solve(const struct pkg_db *db, const struct pkg_request *requests,
	  size_t count, const struct pkg_solve_policy *policy,
	  struct pkg_plan *plan)
{
	struct solve_state state;
	size_t i;
	int ret;

	if (db == NULL || policy == NULL || policy->architecture == NULL ||
	    plan == NULL || (requests == NULL && count != 0) ||
	    db->count >= INT32_MAX || db->count > SIZE_MAX / 64) {
		return (PKG_EINVAL);
	}
	memset(plan, 0, sizeof(*plan));
	memset(&state, 0, sizeof(state));
	state.db = db;
	state.policy = policy;
	state.upgrade = calloc(db->count + 1, 1);
	ret = state.upgrade == NULL ? PKG_ENOMEM : solve_index(&state);
	if (ret == PKG_OK) {
		ret = solve_grow((void **)&state.buffer, &state.buffer_capacity,
				 64, sizeof(*state.buffer));
	}
	if (ret == PKG_OK) {
		ret = solve_exclusive(&state);
	}
	if (ret == PKG_OK) {
		ret = solve_requests(&state, requests, count);
	}
	if (ret == PKG_OK) {
		ret = solve_preserve(&state, requests, count);
	}
	for (i = 0; i < db->count && ret == PKG_OK; i++) {
		ret = solve_dependencies(&state, i, PKG_DEPENDS);
		if (ret == PKG_OK) {
			ret = solve_dependencies(&state, i, PKG_PRE_DEPENDS);
		}
		if (ret == PKG_OK) {
			ret = solve_conflicts(&state, i, PKG_CONFLICTS);
		}
		if (ret == PKG_OK) {
			ret = solve_conflicts(&state, i, PKG_BREAKS);
		}
	}
	if (ret == PKG_OK) {
		ret = solve_search(&state);
	}
	if (ret == PKG_OK && policy->install_recommends) {
		ret = solve_recommends(&state);
	}
	if (ret == PKG_OK) {
		plan->selected = calloc(db->count + 1, 1);
		if (plan->selected == NULL) {
			ret = PKG_ENOMEM;
		} else {
			plan->count = db->count;
			plan->decisions = state.decisions;
			for (i = 0; i < db->count; i++) {
				plan->selected[i] = state.values[i + 1] > 0;
			}
		}
	}
	solve_release(&state);
	return (ret);
}

void
pkg_plan_free(struct pkg_plan *plan)
{
	free(plan->selected);
	memset(plan, 0, sizeof(*plan));
}
