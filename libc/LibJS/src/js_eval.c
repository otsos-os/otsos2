/* !DEFINES!
$define %type js_reference as evaluated assignment target
*/
/* !SPACE!
$space %internal js_binary, js_reference_get, js_reference_set
$space %export js_execute, js_invoke
*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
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

#include "js_internal.h"
#include <stdio.h>
#include <string.h>

typedef struct js_reference {
	js_value object;
	const char *key;
	js_prop *binding;
} js_reference;

static js_env *
js_env_new(js_vm *vm, js_env *parent, int function_scope)
{
	js_env *env;

	env = js_alloc(vm, sizeof(*env));
	if (env != NULL) {
		env->parent = parent;
		env->function_scope = function_scope;
	}
	return (env);
}

static js_value
js_function_value(js_vm *vm, js_node *node, js_env *env, js_value this_value)
{
	js_value fn;

	fn = js_new_object(vm);
	if (fn.type == JS_OBJECT) {
		fn.u.object->function = node;
		fn.u.object->closure = env;
		fn.u.object->lexical_this = this_value;
		if (!(node->flags & 1)) {
			js_set(vm, fn, "prototype", js_new_object(vm));
		}
	}
	return (fn);
}

static js_value
js_read_name(js_vm *vm, js_env *env, const char *name, int allow_missing)
{
	js_value value;
	js_prop *binding;
	char error[192];

	binding = js_binding(vm, env, name, 0, 0);
	if (binding != NULL)
		return (binding->value);
	value = js_get(vm, vm->global, name);
	if (value.type == JS_UNDEFINED && !allow_missing &&
	    strcmp(name, "undefined") != 0) {
		snprintf(error, sizeof(error),
			 "ReferenceError: %s is not defined", name);
		js_throw(vm, error);
	}
	return (value);
}

static js_reference
js_reference_get(js_vm *vm, js_node *node, js_env *env, js_value this_value)
{
	js_reference ref;
	js_value key;
	int flow;

	memset(&ref, 0, sizeof(ref));
	flow = 0;
	if (node != NULL && node->kind == N_NAME) {
		ref.binding = js_binding(vm, env, node->text, 0, 0);
		if (ref.binding == NULL) {
			ref.object = vm->global;
			ref.key = node->text;
		}
	} else if (node != NULL && node->kind == N_MEMBER) {
		ref.object = js_execute(vm, node->a, env, this_value, &flow);
		ref.key = node->text;
		if (ref.key == NULL) {
			key = js_execute(vm, node->b, env, this_value, &flow);
			ref.key = js_to_string(vm, key);
		}
	} else
		js_throw(vm, "ReferenceError: invalid assignment target");
	return (ref);
}

static js_value
js_reference_read(js_vm *vm, js_reference ref)
{
	if (ref.binding != NULL)
		return (ref.binding->value);
	return (ref.key != NULL ? js_get(vm, ref.object, ref.key)
				: js_undefined());
}

static void
js_reference_set(js_vm *vm, js_reference ref, js_value value)
{
	if (ref.binding != NULL) {
		if (ref.binding->readonly) {
			js_throw(vm, "TypeError: assignment to const");
		} else
			ref.binding->value = value;
	} else if (ref.key != NULL) {
		js_set(vm, ref.object, ref.key, value);
	}
}

static int
js_equal(js_vm *vm, js_value a, js_value b, int strict)
{
	if (a.type == b.type) {
		switch (a.type) {
		case JS_UNDEFINED:
		case JS_NULL:
			return (1);
		case JS_BOOL:
			return (a.u.boolean == b.u.boolean);
		case JS_NUMBER:
			return (a.u.number == b.u.number);
		case JS_STRING:
			return (a.length == b.length &&
			    memcmp(a.u.string, b.u.string, a.length) == 0);
		case JS_OBJECT:
			return (a.u.object == b.u.object);
		}
	}
	if (strict)
		return (0);
	if ((a.type == JS_NULL && b.type == JS_UNDEFINED) ||
	    (b.type == JS_NULL && a.type == JS_UNDEFINED))
		return (1);
	if ((a.type == JS_NUMBER || a.type == JS_BOOL || a.type == JS_STRING) &&
	    (b.type == JS_NUMBER || b.type == JS_BOOL || b.type == JS_STRING)) {
		return (js_to_number(vm, a) == js_to_number(vm, b));
	}
	return (0);
}

double
js_remainder(double a, double b)
{
	double divisor;
	int negative;

	if (a != a || b != b || b == 0 || a == __builtin_inf() ||
	    a == -__builtin_inf()) {
		return (__builtin_nan(""));
	}
	if (b == __builtin_inf() || b == -__builtin_inf())
		return (a);
	negative = a < 0;
	if (negative)
		a = -a;
	if (b < 0)
		b = -b;
	/* Binary reduction avoids integer overflow and a libm dependency. */
	while (a >= b) {
		divisor = b;
		while (divisor <= a / 2)
			divisor *= 2;
		a -= divisor;
	}
	return (negative ? -a : a);
}

static uint32_t
js_uint32(js_vm *vm, js_value value)
{
	double number;

	number = js_to_number(vm, value);
	if (number != number || number == __builtin_inf() ||
	    number == -__builtin_inf())
		return (0);
	number = js_remainder(number, 4294967296.0);
	number = (double)(int64_t)number;
	if (number < 0)
		number += 4294967296.0;
	return ((uint32_t)number);
}

static double
js_signed32(uint32_t word)
{
	return (word >= 0x80000000u ? (double)word - 4294967296.0 :
	    (double)word);
}

static js_value
js_binary(js_vm *vm, int op, js_value a, js_value b)
{
	js_value proto;
	js_object *scan;
	const char *left, *right;
	char *joined;
	size_t l, r;
	double x, y;
	uint32_t word, shift;
	int cmp, equal;

	if (op == ',')
		return (b);
	if (op == T_INSTANCEOF) {
		if (!js_is_callable(b)) {
			js_throw(vm, "TypeError: instanceof requires a constructor");
			return (js_undefined());
		}
		proto = js_get(vm, b, "prototype");
		if (proto.type != JS_OBJECT) {
			js_throw(vm, "TypeError: constructor prototype is not an object");
			return (js_undefined());
		}
		if (a.type != JS_OBJECT)
			return (js_bool(0));
		for (scan = a.u.object->prototype; scan && js_step(vm);
		    scan = scan->prototype) {
			if (scan == proto.u.object)
				return (js_bool(1));
		}
		return (js_bool(0));
	}
	if (op == '&' || op == '|' || op == '^' || op == T_SHL ||
	    op == T_SHR || op == T_USHR) {
		word = js_uint32(vm, a);
		shift = js_uint32(vm, b);
		if (op == '&')
			word &= shift;
		else if (op == '|')
			word |= shift;
		else if (op == '^')
			word ^= shift;
		else {
			shift &= 31;
			if (op == T_SHL)
				word <<= shift;
			else if (op == T_SHR && shift && (word & 0x80000000u))
				word = (word >> shift) | (~0u << (32 - shift));
			else
				word >>= shift;
		}
		return (js_number(op == T_USHR ? (double)word : js_signed32(word)));
	}
	if (op == T_IN) {
		if (b.type != JS_OBJECT) {
			js_throw(
			    vm,
			    "TypeError: right operand of in is not an object");
			return (js_undefined());
		}
		left = js_to_string(vm, a);
		return (js_bool(
		    left != NULL &&
		    (js_has_own(vm, b, left) ||
		     js_builtin_property(vm, b, left).type != JS_UNDEFINED)));
	}
	if (op == T_EQ || op == T_NE || op == T_STRICT_EQ ||
	    op == T_STRICT_NE) {
		equal =
		    js_equal(vm, a, b, op == T_STRICT_EQ || op == T_STRICT_NE);
		return (
		    js_bool(op == T_NE || op == T_STRICT_NE ? !equal : equal));
	}
	if (op == '+' && (a.type == JS_STRING || b.type == JS_STRING)) {
		left = js_to_string(vm, a);
		right = js_to_string(vm, b);
		if (left == NULL || right == NULL)
			return (js_undefined());
		l = js_text_length(a, left);
		r = js_text_length(b, right);
		if (l + r > JS_MAX_STRING) {
			js_throw(vm, "RangeError: string limit exceeded");
			return (js_undefined());
		}
		joined = js_alloc(vm, l + r + 1);
		if (joined == NULL)
			return (js_undefined());
		memcpy(joined, left, l);
		memcpy(joined + l, right, r + 1);
		a.type = JS_STRING;
		a.u.string = joined;
		a.length = l + r;
		return (a);
	}
	if (a.type == JS_STRING && b.type == JS_STRING &&
	    (op == '<' || op == '>' || op == T_LE || op == T_GE)) {
		cmp = memcmp(a.u.string, b.u.string,
		    a.length < b.length ? a.length : b.length);
		if (!cmp && a.length != b.length)
			cmp = a.length < b.length ? -1 : 1;
		return (js_bool(op == '<'    ? cmp < 0
				: op == '>'  ? cmp > 0
				: op == T_LE ? cmp <= 0
					     : cmp >= 0));
	}
	x = js_to_number(vm, a);
	y = js_to_number(vm, b);
	switch (op) {
	case '+':
		return (js_number(x + y));
	case '-':
		return (js_number(x - y));
	case '*':
		return (js_number(x * y));
	case '/':
		return (js_number(x / y));
	case '%':
		return (js_number(js_remainder(x, y)));
	case '<':
		return (js_bool(x < y));
	case '>':
		return (js_bool(x > y));
	case T_LE:
		return (js_bool(x <= y));
	case T_GE:
		return (js_bool(x >= y));
	default:
		return (js_undefined());
	}
}

/* var is scoped to the function; block environments hold let and const. */
static void
js_hoist_vars(js_vm *vm, js_node *node, js_env *env)
{
	js_node *item;

	if (node == NULL || !js_step(vm))
		return;
	if (env == vm->global_env)
		env = vm->global_object_env;
	if (node->kind == N_FUNCTION)
		return;
	if (node->kind == N_VAR) {
		for (item = node->a; item != NULL; item = item->next) {
			if (!(item->flags & 2)) {
				js_binding(vm, env, item->text, 1, 0);
			}
		}
	} else if (node->kind == N_BLOCK) {
		for (item = node->a; item != NULL; item = item->next) {
			js_hoist_vars(vm, item, env);
		}
	} else if (node->kind == N_IF) {
		js_hoist_vars(vm, node->b, env);
		js_hoist_vars(vm, node->c, env);
	} else if (node->kind == N_TRY) {
		js_hoist_vars(vm, node->a, env);
		js_hoist_vars(vm, node->b, env);
		js_hoist_vars(vm, node->c, env);
	} else if (node->kind == N_SWITCH) {
		for (item = node->b; item; item = item->next)
			js_hoist_vars(vm, item, env);
	} else if (node->kind == N_CASE) {
		for (item = node->b; item; item = item->next)
			js_hoist_vars(vm, item, env);
	} else if (node->kind == N_WHILE || node->kind == N_DO)
		js_hoist_vars(vm, node->b, env);
	else if (node->kind == N_FOR || node->kind == N_FOR_OF ||
		 node->kind == N_FOR_IN) {
		js_hoist_vars(vm, node->a, env);
		js_hoist_vars(vm, node->d, env);
	}
}

js_value
js_invoke(js_vm *vm, js_value fn, js_value this_value, int argc,
	  const js_value *argv)
{
	js_value result, args;
	js_object *object;
	js_env *env;
	js_node *param;
	js_prop *binding;
	int i, flow;

	if (!js_step(vm))
		return (js_undefined());
	if (!js_is_callable(fn)) {
		js_throw(vm, "TypeError: value is not callable");
		return (js_undefined());
	}
	if (++vm->depth > vm->options.depth_limit) {
		vm->depth--;
		vm->fatal = 1;
		js_throw(vm, "RangeError: call depth limit exceeded");
		return (js_undefined());
	}
	object = fn.u.object;
	result = js_undefined();
	if (object->native != NULL) {
		result = object->native(vm, this_value, argc, argv,
					object->userdata);
	} else {
		env = js_env_new(vm, object->closure, 1);
		if (env != NULL) {
			if (object->function->flags & 1) {
				this_value = object->lexical_this;
			}
			if (object->function->text != NULL) {
				binding = js_binding(
				    vm, env, object->function->text, 1, 0);
				if (binding != NULL)
					binding->value = fn;
			}
			args = js_new_array(vm);
			for (i = 0; i < argc; i++)
				js_array_push(vm, args, argv[i]);
			if (!(object->function->flags & 1)) {
				binding =
				    js_binding(vm, env, "arguments", 1, 0);
				if (binding != NULL)
					binding->value = args;
			}
			i = 0;
			for (param = object->function->a; param;
			     param = param->next) {
				binding =
				    js_binding(vm, env, param->text, 1, 0);
				if (binding != NULL) {
					if (param->flags & 4) {
						binding->value =
						    js_new_array(vm);
						while (i < argc)
							js_array_push(
							    vm, binding->value,
							    argv[i++]);
					} else {
						binding->value =
						    i < argc ? argv[i]
							     : js_undefined();
						if (binding->value.type ==
							JS_UNDEFINED &&
						    param->a != NULL) {
							flow = 0;
							binding->value =
							    js_execute(
								vm, param->a,
								env, this_value,
								&flow);
						}
					}
				}
				i++;
			}
			js_hoist_vars(vm, object->function->b, env);
			flow = 0;
			result = js_execute(vm, object->function->b, env,
					    this_value, &flow);
			if (flow != 1)
				result = js_undefined();
		}
	}
	vm->depth--;
	return (result);
}

static js_value
js_run_node(js_vm *vm, js_node *node, js_env *env, js_value this_value,
	    int *flow)
{
	js_reference ref;
	js_value value, left, right, fn, args[JS_MAX_ARGS];
	js_node *item, *param;
	js_env *scope, *next_scope;
	js_prop *binding, *scan_binding;
	const char *key, *type;
	size_t length, index;
	int count, op, local_flow;

	value = js_undefined();
	switch (node->kind) {
	case N_EMPTY:
		return (value);
	case N_LITERAL:
		return (node->value);
	case N_REGEX:
		return (js_regex_create(vm, node->text, node->value.u.string));
	case N_NAME:
		if (strcmp(node->text, "this") == 0)
			return (this_value);
		return (js_read_name(vm, env, node->text, 0));
	case N_MEMBER:
		ref = js_reference_get(vm, node, env, this_value);
		return (js_reference_read(vm, ref));
	case N_EXPR:
		return (js_execute(vm, node->a, env, this_value, flow));
	case N_BLOCK:
		scope = node->flags ? env : js_env_new(vm, env, 0);
		if (scope == NULL)
			return (value);
		if (node->flags)
			js_hoist_vars(vm, node, scope);
		for (item = node->a; item; item = item->next) {
			if (item->kind == N_FUNCTION && (item->flags & 2)) {
				binding = js_binding(vm,
						     scope == vm->global_env
							 ? vm->global_object_env
							 : scope,
						     item->text, 1, 0);
				if (binding != NULL)
					binding->value = js_function_value(
					    vm, item, scope, this_value);
			}
		}
		for (item = node->a; item && !*flow && vm->error[0] == '\0';
		     item = item->next) {
			value = js_execute(vm, item, scope, this_value, flow);
		}
		return (value);
	case N_FUNCTION:
		return (node->flags & 2
			    ? value
			    : js_function_value(vm, node, env, this_value));
	case N_VAR:
		for (item = node->a; item; item = item->next) {
			scope = env;
			if (!(item->flags & 2)) {
				while (scope->parent != NULL &&
				       !scope->function_scope) {
					scope = scope->parent;
				}
				if (scope == vm->global_env)
					scope = vm->global_object_env;
			}
			binding = js_binding(vm, scope, item->text, 1,
					     item->flags & 1);
			if (binding != NULL && item->a != NULL) {
				binding->value = js_execute(vm, item->a, env,
							    this_value, flow);
			}
		}
		return (value);
	case N_CALL:
	case N_NEW:
		left = vm->global;
		if (node->a != NULL && node->a->kind == N_MEMBER) {
			ref = js_reference_get(vm, node->a, env, this_value);
			left = ref.object;
			fn = js_reference_read(vm, ref);
		} else
			fn = js_execute(vm, node->a, env, this_value, flow);
		count = 0;
		for (item = node->b; item; item = item->next) {
			if (item->kind == N_SPREAD) {
				right = js_execute(vm, item->a, env, this_value,
						   flow);
				if (js_iterable_length(vm, right, &length) != 0)
					return (value);
				if (length > (size_t)(JS_MAX_ARGS - count)) {
					js_throw(vm, "RangeError: spread "
						     "exceeds argument limit");
					return (value);
				}
				for (index = 0; index < length && js_step(vm);
				     index++) {
					args[count++] =
					    js_get_index(vm, right, index);
				}
				continue;
			}
			if (count == JS_MAX_ARGS) {
				js_throw(vm,
					 "RangeError: too many call arguments");
				return (value);
			}
			args[count++] =
			    js_execute(vm, item, env, this_value, flow);
		}
		if (node->kind == N_NEW) {
			if (!js_is_callable(fn) ||
			    (fn.u.object->function &&
			     (fn.u.object->function->flags & 1))) {
				js_throw(
				    vm,
				    "TypeError: value is not a constructor");
				return (value);
			}
			left = js_new_object(vm);
			right = js_get(vm, fn, "prototype");
			if (left.type == JS_OBJECT && right.type == JS_OBJECT) {
				left.u.object->prototype = right.u.object;
			}
			value = js_invoke(vm, fn, left, count, args);
			return (value.type == JS_OBJECT ? value : left);
		}
		return (js_invoke(vm, fn, left, count, args));
	case N_ASSIGN:
	case N_UPDATE:
		ref = js_reference_get(vm, node->a, env, this_value);
		left = node->op == '=' ? value : js_reference_read(vm, ref);
		if (node->kind == N_UPDATE) {
			left = js_number(js_to_number(vm, left));
			value = js_number(left.u.number +
					  (node->op == T_INC ? 1 : -1));
		} else {
			right = js_execute(vm, node->b, env, this_value, flow);
			op = node->op == T_ADD_SET   ? '+'
			     : node->op == T_SUB_SET ? '-'
			     : node->op == T_MUL_SET ? '*'
			     : node->op == T_MOD_SET ? '%'
			     : node->op == T_AND_SET ? '&'
			     : node->op == T_OR_SET ? '|'
			     : node->op == T_XOR_SET ? '^'
			     : node->op == T_SHL_SET ? T_SHL
			     : node->op == T_SHR_SET ? T_SHR
			     : node->op == T_USHR_SET ? T_USHR
						     : '/';
			value = node->op == '='
				    ? right
				    : js_binary(vm, op, left, right);
		}
		if (vm->error[0] == '\0')
			js_reference_set(vm, ref, value);
		return (node->kind == N_UPDATE && node->flags ? left : value);
	case N_BINARY:
		left = js_execute(vm, node->a, env, this_value, flow);
		if (node->op == T_AND && !js_truthy(left))
			return (left);
		if (node->op == T_OR && js_truthy(left))
			return (left);
		if (node->op == T_NULLISH && left.type != JS_UNDEFINED &&
		    left.type != JS_NULL)
			return (left);
		right = js_execute(vm, node->b, env, this_value, flow);
		return (node->op == T_AND || node->op == T_OR ||
				node->op == T_NULLISH
			    ? right
			    : js_binary(vm, node->op, left, right));
	case N_UNARY:
		if (node->op == T_DELETE) {
			ref = js_reference_get(vm, node->a, env, this_value);
			return (js_bool(ref.binding == NULL &&
					ref.key != NULL &&
					js_delete(vm, ref.object, ref.key)));
		}
		if (node->op == T_ID && node->a != NULL &&
		    node->a->kind == N_NAME) {
			left = js_read_name(vm, env, node->a->text, 1);
		} else
			left = js_execute(vm, node->a, env, this_value, flow);
		if (node->op == '!')
			return (js_bool(!js_truthy(left)));
		if (node->op == '~')
			return (js_number(js_signed32(~js_uint32(vm, left))));
		if (node->op == '+')
			return (js_number(js_to_number(vm, left)));
		if (node->op == '-')
			return (js_number(-js_to_number(vm, left)));
		if (node->op == T_END)
			return (value);
		type = left.type == JS_UNDEFINED ? "undefined"
		       : left.type == JS_BOOL	 ? "boolean"
		       : left.type == JS_NUMBER	 ? "number"
		       : left.type == JS_STRING	 ? "string"
		       : js_is_callable(left)	 ? "function"
						 : "object";
		return (js_string(vm, type));
	case N_COND:
	case N_IF:
		left = js_execute(vm, node->a, env, this_value, flow);
		return (js_execute(vm, js_truthy(left) ? node->b : node->c, env,
				   this_value, flow));
	case N_TEMPLATE:
		value.type = JS_STRING;
		value.u.string = "";
		for (item = node->a; item && js_step(vm); item = item->next) {
			right = js_execute(vm, item, env, this_value, flow);
			value = js_binary(vm, '+', value, right);
		}
		return (value);
	case N_ARRAY:
	case N_OBJECT:
		value = node->kind == N_ARRAY ? js_new_array(vm)
					      : js_new_object(vm);
		for (item = node->a; item && vm->error[0] == '\0';
		     item = item->next) {
			if (item->kind == N_SPREAD) {
				right = js_execute(vm, item->a, env, this_value,
						   flow);
				if (node->kind == N_OBJECT)
					js_copy_properties(vm, value, right);
				else {
					if (js_iterable_length(vm, right,
							       &length) != 0)
						return (value);
					for (index = 0;
					     index < length && js_step(vm);
					     index++) {
						js_array_push(
						    vm, value,
						    js_get_index(vm, right,
								 index));
					}
				}
				continue;
			}
			right = js_execute(
			    vm, node->kind == N_ARRAY ? item : item->a, env,
			    this_value, flow);
			if (node->kind == N_ARRAY)
				js_array_push(vm, value, right);
			else
				js_set(vm, value, item->text, right);
		}
		return (value);
	case N_RETURN:
		value = js_execute(vm, node->a, env, this_value, flow);
		*flow = 1;
		return (value);
	case N_THROW:
		value = js_execute(vm, node->a, env, this_value, flow);
		if (vm->error[0] != '\0')
			return (value);
		key = js_to_string(vm, value);
		if (key != NULL) {
			js_throw(vm, *key != '\0' ? key : "Uncaught exception");
			vm->exception = value;
			vm->has_exception = 1;
		}
		return (value);
	case N_TRY: {
		js_value pending, final_value;
		char error[sizeof(vm->error)];
		int saved_flow, has_exception;

		value = js_execute(vm, node->a, env, this_value, flow);
		if (vm->fatal)
			return (value);
		if (vm->error[0] != '\0' && (node->flags & 1)) {
			memcpy(error, vm->error, sizeof(error));
			pending = vm->exception;
			has_exception = vm->has_exception;
			vm->error[0] = '\0';
			vm->has_exception = 0;
			if (!has_exception) {
				pending = js_new_object(vm);
				key = strchr(error, ':');
				js_set(vm, pending, "name",
				       key != NULL
					   ? js_string_n(vm, error,
							 (size_t)(key - error))
					   : js_string(vm, "Error"));
				if (key != NULL) {
					key++;
					if (*key == ' ')
						key++;
				}
				js_set(
				    vm, pending, "message",
				    js_string(vm, key != NULL ? key : error));
			}
			scope = js_env_new(vm, env, 0);
			if (scope == NULL)
				return (value);
			if (node->text != NULL) {
				binding =
				    js_binding(vm, scope, node->text, 1, 0);
				if (binding != NULL)
					binding->value = pending;
			}
			*flow = 0;
			value =
			    js_execute(vm, node->b, scope, this_value, flow);
		}
		if (node->c == NULL || vm->fatal)
			return (value);
		memcpy(error, vm->error, sizeof(error));
		pending = vm->exception;
		has_exception = vm->has_exception;
		saved_flow = *flow;
		vm->error[0] = '\0';
		vm->has_exception = 0;
		*flow = 0;
		final_value = js_execute(vm, node->c, env, this_value, flow);
		if (*flow || vm->error[0] != '\0')
			return (final_value);
		memcpy(vm->error, error, sizeof(error));
		vm->exception = pending;
		vm->has_exception = has_exception;
		*flow = saved_flow;
		return (value);
	}
	case N_SWITCH:
		left = js_execute(vm, node->a, env, this_value, flow);
		scope = js_env_new(vm, env, 0);
		if (scope == NULL)
			return (value);
		item = NULL;
		for (param = node->b; param && js_step(vm); param = param->next) {
			if (param->flags) {
				item = param;
				continue;
			}
			right = js_execute(vm, param->a, scope, this_value, flow);
			if (vm->error[0] || *flow)
				return (value);
			if (js_equal(vm, left, right, 1)) {
				item = param;
				break;
			}
		}
		for (; item && !*flow && vm->error[0] == '\0'; item = item->next) {
			for (param = item->b; param && !*flow &&
			    vm->error[0] == '\0'; param = param->next)
				value = js_execute(vm, param, scope, this_value, flow);
		}
		if (*flow == 2)
			*flow = 0;
		return (value);
	case N_BREAK:
		*flow = 2;
		return (value);
	case N_CONTINUE:
		*flow = 3;
		return (value);
	case N_FOR_OF:
	case N_FOR_IN:
		left = js_execute(vm, node->b, env, this_value, flow);
		if (node->kind == N_FOR_IN)
			left = js_keys(vm, left);
		if (js_iterable_length(vm, left, &length) != 0)
			return (value);
		for (index = 0; index < length && js_step(vm); index++) {
			scope = js_env_new(vm, env, 0);
			if (scope == NULL)
				break;
			right = js_get_index(vm, left, index);
			item = node->a;
			if (item->kind == N_VAR) {
				item = item->a;
				next_scope = scope;
				if (!(item->flags & 2)) {
					while (next_scope->parent &&
					       !next_scope->function_scope)
						next_scope = next_scope->parent;
					if (next_scope == vm->global_env)
						next_scope =
						    vm->global_object_env;
				}
				binding = js_binding(vm, next_scope, item->text,
						     1, item->flags & 1);
				if (binding != NULL)
					binding->value = right;
			} else {
				ref = js_reference_get(vm, item, scope,
						       this_value);
				js_reference_set(vm, ref, right);
			}
			local_flow = 0;
			value = js_execute(vm, node->d, scope, this_value,
					   &local_flow);
			if (local_flow == 1) {
				*flow = 1;
				return (value);
			}
			if (local_flow == 2)
				break;
		}
		return (js_undefined());
	case N_WHILE:
	case N_FOR:
	case N_DO:
		scope = js_env_new(vm, env, 0);
		if (scope == NULL)
			return (value);
		if (node->kind == N_FOR)
			js_execute(vm, node->a, scope, this_value, flow);
		while (js_step(vm)) {
			item = node->kind == N_FOR ? node->b : node->a;
			if (node->kind != N_DO && item != NULL &&
			    !js_truthy(
				js_execute(vm, item, scope, this_value, flow)))
				break;
			local_flow = 0;
			value = js_execute(
			    vm, node->kind == N_FOR ? node->d : node->b, scope,
			    this_value, &local_flow);
			if (local_flow == 1) {
				*flow = 1;
				return (value);
			}
			if (local_flow == 2)
				break;
			if (node->kind == N_DO &&
			    !js_truthy(js_execute(vm, node->a, scope,
						  this_value, flow)))
				break;
			if (node->kind == N_FOR) {
				if (node->a != NULL && node->a->kind == N_VAR &&
				    node->a->a != NULL &&
				    (node->a->a->flags & 2)) {
					next_scope =
					    js_env_new(vm, scope->parent, 0);
					if (next_scope == NULL)
						break;
					for (scan_binding = scope->bindings;
					     scan_binding;
					     scan_binding =
						 scan_binding->next) {
						binding = js_binding(
						    vm, next_scope,
						    scan_binding->key, 1,
						    scan_binding->readonly);
						if (binding != NULL)
							binding->value =
							    scan_binding->value;
					}
					scope = next_scope;
				}
				js_execute(vm, node->c, scope, this_value,
					   flow);
			}
		}
		return (js_undefined());
	default:
		js_throw(vm, "Unsupported syntax tree node");
		return (value);
	}
}

js_value
js_execute(js_vm *vm, js_node *node, js_env *env, js_value this_value,
	   int *flow)
{
	js_value value;

	if (node == NULL || !js_step(vm))
		return (js_undefined());
	if (++vm->depth > vm->options.depth_limit) {
		vm->depth--;
		vm->fatal = 1;
		js_throw(vm, "RangeError: evaluation depth limit exceeded");
		return (js_undefined());
	}
	value = js_run_node(vm, node, env, this_value, flow);
	vm->depth--;
	return (value);
}
