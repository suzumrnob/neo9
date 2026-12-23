MODULE Table;
FROM InOut IMPORT WriteString, WriteLn;
FROM RealInOut IMPORT WriteReal, WriteFix, WriteLongReal;
FROM MathLib0 IMPORT sin, cos, sqrt, exp, arctan;
VAR x: REAL;
BEGIN
  WriteString("     x      sin x      cos x     sqrt x          exp x"); WriteLn;
  x := 0.0;
  WHILE x < 3.3 DO
    WriteFix(x, 6, 2); WriteFix(sin(x), 11, 5); WriteFix(cos(x), 11, 5);
    WriteFix(sqrt(x), 11, 5); WriteReal(exp(x), 15); WriteLn;
    x := x + 0.4
  END;
  WriteString("pi ="); WriteLongReal(4.0 * LONG(arctan(1.0)), 11, 7); WriteLn
END Table.
