foreign import: C {
func printf(str: u8*, var...args);
}

func main()
{
	var x: i32 = 5;

	// expect: -6
	printf("%d\n", ~x);
	// expect: -8
	printf("%lld\n", ~7);

	// expect: 0 1
	printf("%d %d\n", if !true 1 else 0, if !false 1 else 0);
	// expect: 0 1
	printf("%d %d\n", if !x 1 else 0, if !0 1 else 0);
}
