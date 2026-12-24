foreign import: C {
func putchar(c: i32);
}

struct S {
	a: i32;
}

const g: i32 = 1.5; // error:16: Type mismatch: ‘i32’ vs ‘float_literal’.

func f(x: i32): i32
{
	return 2.5; // error:9: Type mismatch: ‘i32’ vs ‘float_literal’.
}

func main()
{
	putchar(1.5); // error:10: Type mismatch: ‘i32’ vs ‘float_literal’.
	putchar( // error:2: Function parameter mismatch: ‘putchar’. Expects: 1, Actual: 2
		65, 66);
	const s: S = {
		.a = 1,
		.b = 2, // error:3: Struct ‘S’ does not have a field named ‘b’.
	};
	putchar(s.c); // error:12: Struct ‘S’ does not have a field named ‘c’.
	var x: i32 = 1;
	var y: i64 = 2;
	x = x + y; // error:8: Type mismatch: ‘i32’ vs ‘i64’.
	x += y; // error:4: Type mismatch: ‘i32’ vs ‘i64’.
	if x < y { } // error:7: Type mismatch: ‘i32’ vs ‘i64’.
	if 0 < x < y { } // error:11: Type mismatch: ‘i32’ vs ‘i64’.
	putchar(f(-1.5)); // error:13: Type mismatch: ‘i32’ vs ‘float_literal’.
	var p: i32* = 5; // error:16: Type mismatch: ‘i32*’ vs ‘numeric_literal’.
}
