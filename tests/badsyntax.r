/* a robot with a syntax error directly followed by a digit: the lexer
   has already read the 3 when the parser stops.  Used by regress.sh to
   check that the next robot compiles cleanly (2026). */
main()
{
  int x;
  x = =3;
}
