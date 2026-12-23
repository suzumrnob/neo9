IMPLEMENTATION MODULE Shapes;
FROM InOut IMPORT WriteString, WriteInt;
FROM Storage IMPORT ALLOCATE, DEALLOCATE;
TYPE Stack = POINTER TO Cell; Cell = RECORD x: INTEGER; up: Stack END;
VAR private: INTEGER;
PROCEDURE Bump; BEGIN INC(count); INC(private) END Bump;
PROCEDURE Area(r: INTEGER): INTEGER; BEGIN RETURN r * r * 3 + private END Area;
PROCEDURE Show; BEGIN WriteString(title); WriteInt(private, 3) END Show;
PROCEDURE Recur(n: INTEGER; f: F): INTEGER;
BEGIN IF n = 0 THEN RETURN private ELSE RETURN f(Recur(n - 1, f)) + Area(0) END END Recur;
PROCEDURE New(VAR s: Stack); BEGIN s := NIL END New;
PROCEDURE Push(VAR s: Stack; x: INTEGER); VAR c: Stack; BEGIN NEW(c); c^.x := x; c^.up := s; s := c END Push;
PROCEDURE Pop(VAR s: Stack): INTEGER; VAR c: Stack; x: INTEGER; BEGIN c := s; x := c^.x; s := c^.up; DISPOSE(c); RETURN x END Pop;
BEGIN private := 1; title := "Shapes"; WriteString("[Shapes ready]")
END Shapes.
