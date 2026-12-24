foreign import: C {
func printf(str: u8*, var...args);
func puts(str: u8*);
func putchar(c: i32);
}

struct pair {
	a: i32;
	b: i32;
}

func id(x: i32): i32
{
	return x;
}

func show(x: f64)
{
	printf("%.1f\n", x);
}

func main()
{
	// expect: ABC
	putchar(65);
	putchar(60 + 6);
	putchar(if 1 < 2 67 else 68);
	puts("");

	// expect: 1000
	printf("%d\n", id(1000));

	// expect: 1.5
	show(1.5);
	// expect: 2.0
	show(2);

	// expect: 42 2.5
	printf("%lld %.1f\n", 42, 2.5);

	// expect: 100 200
	const p: pair = { .a = 100, .b = 200 };
	printf("%d %d\n", p.a, p.b);
}
