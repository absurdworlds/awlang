foreign import: C {
func putchar(c: i32);
func puts(str: u8*);
}

struct S {
	a: i32;
}

func get(): i64
{
	return 1;
}

func nothing()
{
	return 1; // error:9: Type mismatch: ‘void’ vs ‘numeric_literal’.
}

func wrong(x: i64): i32
{
	return x; // error:9: Type mismatch: ‘i32’ vs ‘i64’.
}

func main()
{
	var x: i32 = 1;
	var y: i64 = 2;

	putchar(y); // error:10: Type mismatch: ‘i32’ vs ‘i64’.
	putchar("a"); // error:10: Type mismatch: ‘i32’ vs ‘string_literal’.
	puts(&x); // error:7: Type mismatch: ‘u8*’ vs ‘i32&’.

	if x { } // error:5: Type mismatch: ‘bool’ vs ‘i32’.
	if 1 { } // error:5: Type mismatch: ‘bool’ vs ‘numeric_literal’.
	while x { } // error:8: Type mismatch: ‘bool’ vs ‘i32’.
	x = if y 1 else 2; // error:9: Type mismatch: ‘bool’ vs ‘i64’.
	if x < 2 && y { } // error:14: Type mismatch: ‘bool’ vs ‘i64’.

	x = y; // error:6: Type mismatch: ‘i32’ vs ‘i64’.
	x = get(); // error:6: Type mismatch: ‘i32’ vs ‘i64’.
	x = nothing(); // error:6: Type mismatch: ‘i32’ vs ‘void’.
	var z: i32 = y; // error:15: Type mismatch: ‘i32’ vs ‘i64’.
	const s: S = { .a = y }; // error:22: Type mismatch: ‘i32’ vs ‘i64’.
	const t: S = { y }; // error:17: Type mismatch: ‘i32’ vs ‘i64’.
	const a: i32[] = { 1, y }; // error:24: Type mismatch: ‘i32’ vs ‘i64’.
	const b: i32 = { 1 }; // error:17: Type mismatch: ‘i32’ vs ‘initializer list’.
}
