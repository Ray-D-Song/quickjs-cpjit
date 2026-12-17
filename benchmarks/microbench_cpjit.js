function bench(name, fn) {
  const t0 = Date.now();
  const r = fn();
  const ms = Date.now() - t0;
  print(`${name}: ${ms} ms (res=${r})`);
}

// 1. typedarray-sum (50M Int32Array sum)
const arr = new Int32Array(50000);
for (let i = 0; i < arr.length; i++) arr[i] = i & 255;
function sumTA(a) {
  let s = 0;
  for (let rep = 0; rep < 1000; rep++) {
    for (let i = 0; i < a.length; i++) {
      s = (s + a[i]) | 0;
    }
  }
  return s;
}
bench("typedarray-sum", () => sumTA(arr));

// 2. int-arith (50M loop with i32 overflow)
function intArith() {
  let s = 0;
  for (let i = 0; i < 50000000; i++) {
    s += i;
  }
  return s;
}
bench("int-arith", () => intArith());

// 3. float64-dense (20M loop across 20 calls)
function floatDense(n) {
  let s = 1.1;
  for (let i = 0; i < n; i++) {
    s = s * 1.0000001 + 0.5;
  }
  return s;
}
bench("float64-dense", () => {
  let total = 0;
  for (let k = 0; k < 20; k++) total += floatDense(1000000);
  return Math.round(total);
});

// 4. prop-monomorphic (20M own property reads/writes)
function propMono() {
  const o = { a: 1, b: 2, c: 3, d: 4 };
  let s = 0;
  for (let i = 0; i < 5000000; i++) {
    s = (s + o.a + o.b + o.c + o.d) | 0;
    o.a = (o.a + 1) & 15;
  }
  return s;
}
bench("prop-monomorphic", () => propMono());

// 5. oop-polymorphic (10M polymorphic method + field dispatch)
class A { constructor(v) { this.x = v; } calc() { return this.x + 1; } }
class B { constructor(v) { this.y = 0; this.x = v; } calc() { return this.x + 2; } }
class C { constructor(v) { this.y = 0; this.z = 0; this.x = v; } calc() { return this.x + 3; } }
function oopPoly() {
  const objs = [new A(1), new B(2), new C(3)];
  let s = 0;
  for (let i = 0; i < 3000000; i++) {
    const o = objs[i % 3];
    s = (s + o.calc() + o.x) | 0;
  }
  return s;
}
bench("oop-polymorphic", () => oopPoly());
