foreign import: C {
func printf(str: u8*, var...args);
}

func main()
{
	var f: f64 = 1.5;
	// expect: 0 1 0 1 1 0
	printf("%d %d %d %d %d %d\n",
		if f < 1.5 1 else 0,
		if f <= 1.5 1 else 0,
		if f > 1.5 1 else 0,
		if f >= 1.5 1 else 0,
		if f == 1.5 1 else 0,
		if f != 1.5 1 else 0);
	// expect: 1 1 0 0 0 1
	printf("%d %d %d %d %d %d\n",
		if f < 2.5 1 else 0,
		if f <= 2.5 1 else 0,
		if f > 2.5 1 else 0,
		if f >= 2.5 1 else 0,
		if f == 2.5 1 else 0,
		if f != 2.5 1 else 0);
	// expect: 0 0 1 1 0 1
	printf("%d %d %d %d %d %d\n",
		if f < 0.5 1 else 0,
		if f <= 0.5 1 else 0,
		if f > 0.5 1 else 0,
		if f >= 0.5 1 else 0,
		if f == 0.5 1 else 0,
		if f != 0.5 1 else 0);

	var u: u8 = 200;
	// expect: 0 1 0 1 1 0
	printf("%d %d %d %d %d %d\n",
		if u < 200 1 else 0,
		if u <= 200 1 else 0,
		if u > 200 1 else 0,
		if u >= 200 1 else 0,
		if u == 200 1 else 0,
		if u != 200 1 else 0);
	// expect: 0 0 1 1 0 1
	printf("%d %d %d %d %d %d\n",
		if u < 100 1 else 0,
		if u <= 100 1 else 0,
		if u > 100 1 else 0,
		if u >= 100 1 else 0,
		if u == 100 1 else 0,
		if u != 100 1 else 0);
	// expect: 1 1 0 0 0 1
	printf("%d %d %d %d %d %d\n",
		if u < 201 1 else 0,
		if u <= 201 1 else 0,
		if u > 201 1 else 0,
		if u >= 201 1 else 0,
		if u == 201 1 else 0,
		if u != 201 1 else 0);

	var i: i32 = 5;
	// expect: 0 1 0 1 1 0
	printf("%d %d %d %d %d %d\n",
		if i < 5 1 else 0,
		if i <= 5 1 else 0,
		if i > 5 1 else 0,
		if i >= 5 1 else 0,
		if i == 5 1 else 0,
		if i != 5 1 else 0);
	// expect: 1 1 0 0 0 1
	printf("%d %d %d %d %d %d\n",
		if i < 6 1 else 0,
		if i <= 6 1 else 0,
		if i > 6 1 else 0,
		if i >= 6 1 else 0,
		if i == 6 1 else 0,
		if i != 6 1 else 0);
	// expect: 0 0 1 1 0 1
	printf("%d %d %d %d %d %d\n",
		if i < 4 1 else 0,
		if i <= 4 1 else 0,
		if i > 4 1 else 0,
		if i >= 4 1 else 0,
		if i == 4 1 else 0,
		if i != 4 1 else 0);

	// expect: 1 1 0 0 0 1
	printf("%d %d %d %d %d %d\n",
		if 1.5 < 2.5 1 else 0,
		if 1.5 <= 2.5 1 else 0,
		if 1.5 > 2.5 1 else 0,
		if 1.5 >= 2.5 1 else 0,
		if 1.5 == 2.5 1 else 0,
		if 1.5 != 2.5 1 else 0);
	// expect: 0 0 1 1 0 1
	printf("%d %d %d %d %d %d\n",
		if 3 < 2 1 else 0,
		if 3 <= 2 1 else 0,
		if 3 > 2 1 else 0,
		if 3 >= 2 1 else 0,
		if 3 == 2 1 else 0,
		if 3 != 2 1 else 0);
}
