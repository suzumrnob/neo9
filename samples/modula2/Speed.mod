(* run: m2 Speed.mod; time Speed *)
MODULE Speed;
(* 速さの測定。langs.c、speed.b09、speed.pas と同じ計算 *)
FROM InOut IMPORT WriteString, WriteInt, WriteLn;
FROM RealInOut IMPORT WriteFix;
FROM MathLib0 IMPORT sqrt;
IMPORT OS9;
TYPE Matrix = ARRAY [1..256], [1..256] OF REAL;
VAR flag: ARRAY [1..1000000] OF BOOLEAN;
    a, b, c: Matrix; i, j, k, n, count: INTEGER; s, x, t: REAL;

PROCEDURE Fib(n: INTEGER): INTEGER;
BEGIN
  IF n < 2 THEN RETURN n ELSE RETURN Fib(n - 1) + Fib(n - 2) END
END Fib;

PROCEDURE Time(name: ARRAY OF CHAR);
VAR now: REAL;
BEGIN
  now := OS9.Ticks();
  WriteString(name); WriteFix(now - t, 9, 1); WriteString(" ms"); WriteLn;
  t := OS9.Ticks()
END Time;

BEGIN
  WriteString("Modula-2"); WriteLn; t := OS9.Ticks();
  n := Fib(38); WriteInt(n, 10); Time("   fib(38)      ");
  FOR k := 1 TO 20 DO
    FOR i := 1 TO 1000000 DO flag[i] := TRUE END; count := 0;
    FOR i := 2 TO 1000000 DO
      IF flag[i] THEN
        INC(count); j := i + i;
        WHILE j <= 1000000 DO flag[j] := FALSE; INC(j, i) END
      END
    END
  END;
  WriteInt(count, 10); Time("   sieve x20    ");
  FOR i := 1 TO 256 DO FOR j := 1 TO 256 DO a[i, j] := FLOAT(i + j); b[i, j] := FLOAT(i - j) END END;
  FOR n := 1 TO 5 DO
    FOR i := 1 TO 256 DO FOR j := 1 TO 256 DO c[i, j] := 0.0 END END;
    FOR i := 1 TO 256 DO FOR k := 1 TO 256 DO
      x := a[i, k];
      FOR j := 1 TO 256 DO c[i, j] := c[i, j] + x * b[k, j] END
    END END
  END;
  WriteFix(c[4, 6], 10, 0); Time("   matrix 256 x5");
  s := 0.0;
  FOR i := 1 TO 100000000 DO s := s + 1.0 / (FLOAT(i) * FLOAT(i)) END;
  WriteFix(sqrt(s * 6.0), 10, 7); Time("   loop 100M    ")
END Speed.
