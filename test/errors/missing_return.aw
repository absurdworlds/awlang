foreign import: C {
func puts(str: u8*);
}

func empty(): i32 // error:6: Function ‘empty’ must return a value of type ‘i32’.
{
}

func only_then(x: i32): i32 // error:6: Function ‘only_then’ must return a value of type ‘i32’.
{
	if x < 1 {
		return 1;
	}
}

func in_loop(x: i32): i32 // error:6: Function ‘in_loop’ must return a value of type ‘i32’.
{
	while x < 1 {
		return 1;
	}
}

func void_call(): i32 // error:6: Function ‘void_call’ must return a value of type ‘i32’.
{
	puts("");
}

func no_value(): i32
{
	return; // error:2: Function ‘no_value’ must return a value of type ‘i32’.
}
