foreign import: C {
func puts(str: u8*);
func putchar(c: i32);
}

func both(x: i32): i32
{
	if x < 2 {
		return 65;
	} else {
		return 66;
	}
}

func only_then(x: i32)
{
	if x < 2 {
		return;
	} else {
		puts("else");
	}
	puts("after");
}

func only_else(x: i32)
{
	if x < 2 {
		puts("then");
	} else {
		return;
	}
	puts("after");
}

func in_loop()
{
	var i: i32 = 0;
	while i < 10 {
		i += 1;
		if i == 3 {
			puts("3");
			return;
		}
	}
	puts("unreachable");
}

func main()
{
	// expect: AB
	putchar(both(1));
	putchar(both(2));
	puts("");

	// expect: else
	// expect: after
	only_then(1);
	only_then(2);

	// expect: then
	// expect: after
	only_else(1);
	only_else(2);

	// expect: 3
	in_loop();

	return;
	puts("unreachable");
}
