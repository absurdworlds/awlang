module a;
module b; // error:1: Module can be declared only once.

struct S { a: i32; b: i32; }

func main()
{
	const s: S = { .a = 1, 2 }; // error:25: Mixing different kinds of initializers is not allowed.
	const t: S = { 1, .b = 2 }; // error:20: Mixing different kinds of initializers is not allowed.
}
