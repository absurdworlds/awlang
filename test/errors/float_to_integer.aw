foreign import: C {
func puts(str: u8*);
func putchar(c: i32);
}

func main()
{
	putchar(1.5);
	puts("");
}
