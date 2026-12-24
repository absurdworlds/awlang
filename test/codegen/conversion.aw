foreign import: C {
func printf(str: u8*, var...args);
func putchar(c: i32);
func puts(str: u8*);
}

struct S {
	a: i32;
	b: f32;
}

func implicit(x: i32): i32
{
	x + 1
}

func implicit_literal(): i64
{
	42
}

func alias(x: int): i32
{
	return x;
}

func both(x: i32): i32
{
	if x < 1 { return 1; } else { return 2; }
}

func nested(x: i32): i32
{
	while x < 1 {
		puts("never");
	}
	{
		return x;
	}
}

func make(x: int): S
{
	return { .a = x, .b = 0.5 };
}

func print(str: u8*)
{
	puts(str);
}

func main()
{
	// expect: 2 42 3
	printf("%d %lld %d\n", implicit(1), implicit_literal(), alias(3));
	// expect: 1 2 7
	printf("%d %d %d\n", both(0), both(5), nested(7));

	const s = make(4);
	// expect: 4 0.5
	printf("%d %g\n", s.a, s.b as f64);

	var c: u8[] = { 72, 105, 0 };
	// expect: Hi
	printf("%s\n", &c);

	var x: i32 = 1;
	var y: i32 = 2;
	x = y = 5;
	const flag: bool = x == y;
	var text: u8* = "yes";
	if flag && !(x < 3) {
		// expect: yes
		print(text);
	}
	text = "no";
	// expect: no
	print(if flag text else "?");

	var null: u8* = 0;
	// expect: 1 1 0
	printf("%d %d %d\n", if null == 0 1 else 0, if 5 as bool 1 else 0, if 0 as bool 1 else 0);
}
