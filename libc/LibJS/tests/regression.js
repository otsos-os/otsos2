function assert(value, message) {
	if (!value) throw message;
}

var original = [1, 2, 3];
assert([...original, 4].join(',') == '1,2,3,4', 'array spread');
assert(Math.max(...original) == 3, 'call spread');
assert(({...{a: 1}, b: 2}).b == 2, 'object spread');
function sum(first = 1, ...rest) {
	return first + rest.reduce((a, b) => a + b, 0);
}
assert(sum(undefined, 2, 3) == 6, 'default and rest parameters');
assert(((first = 2, ...rest) => first + rest.length)(undefined, 1) == 3,
	'arrow parameters');
assert(`answer: ${sum(1, 2)}!` == 'answer: 3!', 'template literal');
assert(`nested ${`value ${1 + 2}`}` == 'nested value 3', 'nested template');
var loop = 0;
for (let value of original) loop += value;
assert(loop == 6, 'for of');
var keys = [];
for (var key in {first: 1, second: 2}) keys.push(key);
assert(keys.join(',') == 'first,second', 'for in ordering');
do { loop--; } while (loop > 0);
assert(loop == 0, 'do while');
assert((null ?? 3) == 3 && (0 ?? 3) == 0, 'nullish operator');
var holes = Array(3), visits = 0;
holes[1] = 7;
var mapped = holes.map(x => { visits++; return x * 2; });
assert(visits == 1 && mapped.length == 3 && !('0' in mapped), 'sparse map');
assert(holes.slice(0, undefined).length == 3, 'slice undefined end');
assert(holes.indexOf(undefined) == -1 && holes.includes(undefined),
	'sparse search');
mapped.length = 1;
assert(!Object.hasOwn(mapped, '1'), 'array shrinking');
assert(Array.from({length: -5}).length == 0, 'negative array like length');
assert(original.some(x => x == 2) && original.every(x => x > 0),
	'array predicates');
assert(original.find(x => x > 1) == 2 && original.findIndex(x => x > 1) == 1,
	'array find');
assert(original.reduceRight((a, x) => a + x, '') == '321', 'reduceRight');
var reordered = Array.of(1, 2, 3);
reordered.unshift(0);
assert(reordered.shift() == 0 && reordered.reverse().at(-1) == 1,
	'array mutation');
assert(Object.keys({b: 1, '2': 2, '1': 3, a: 4}).join(',') == '1,2,b,a',
	'property ordering');
var object = Object.assign({}, {a: 1}, {b: 2});
assert(Object.values(object).join(',') == '1,2', 'Object.values');
assert(Object.entries(object)[0][0] == 'a', 'Object.entries');
assert(delete object.a && !('a' in object), 'delete');
function receiver(a, b) { return this.base + a + b; }
assert(receiver.apply({base: 4}, [1, 2]) == 7, 'apply');
assert(receiver.bind({base: 4}, 1)(2) == 7, 'bind');
assert('hello'.startsWith('he') && 'hello'.endsWith('lo'), 'string predicates');
assert('x'.repeat(3) == 'xxx' && '7'.padStart(3, '0') == '007', 'string padding');
assert('a-b-a'.replaceAll('a', 'xy') == 'xy-b-xy', 'replaceAll');
assert('\u041f\u0440\u0438\u0432\u0435\u0442' == 'Привет', 'Unicode escape');
assert(0xff == 255 && 0b101 == 5 && 0o17 == 15, 'radix literals');
assert(1e999999 == Infinity && 1e-999999 == 0, 'bounded exponents');
assert(Number.isNaN(NaN) && !Number.isNaN('x'), 'Number.isNaN');
var json = JSON.parse('{"a":[1,true,null],"s":"\\u041f"}');
assert(json.a[1] && json.s == 'П', 'JSON.parse');
assert(JSON.stringify({a: undefined, b: [undefined, NaN]}) == '{"b":[null,null]}',
	'JSON.stringify omission');
function Counter(value) { this.value = value; }
Counter.prototype.read = function() { return this.value; };
assert(new Counter(42).read() == 42, 'constructor prototype');
assert(new Array(2).length == 2, 'native constructor');
var caught = false, finalized = false;
try { throw {message: 'custom'}; }
catch (error) { caught = error.message == 'custom'; }
finally { finalized = true; }
assert(caught && finalized, 'catch thrown value and finally');
try { null.missing; }
catch (error) { assert(error.name == 'TypeError', 'catch runtime error'); }
function finalReturn() {
	try { return 1; } finally { return 2; }
}
assert(finalReturn() == 2, 'finally overrides return');
try { throw new Error('failure'); }
catch (error) { assert(error.message == 'failure', 'Error constructor'); }
try { JSON.parse('{"broken":}'); }
catch (error) { assert(error.name == 'SyntaxError', 'invalid JSON'); }
var cyclic = {};
cyclic.self = cyclic;
try { JSON.stringify(cyclic); }
catch (error) { assert(error.name == 'TypeError', 'JSON cycle'); }

'regression passed';
