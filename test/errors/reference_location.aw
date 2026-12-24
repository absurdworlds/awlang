
foreign import: C {
func putchar(c: i32);
}

func main()
{
	putchar(unknown); // error:10: Undefined variable: ‘unknown’.
	undefined(1); // error:2: Undefined function: ‘undefined’.
	var x: i32 = 1 +
		(2 * missing); // error:8: Undefined variable: ‘missing’.
	x += missing; // error:7: Undefined variable: ‘missing’.
	if x < missing { // error:9: Undefined variable: ‘missing’.
		putchar(nested(x)); // error:11: Undefined function: ‘nested’.
	}
}
