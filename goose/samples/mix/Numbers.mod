IMPLEMENTATION MODULE Numbers;
(* mix.goose の部品 (Modula-2) *)
(* run: copy /h0/PKG/goose/samples/mix/Numbers.def Numbers.def ; m2 Numbers.mod ; copy Numbers /h0/CMDS/Numbers ; goose /h0/PKG/goose/samples/mix/mix.goose *)

PROCEDURE Gcd(a, b: INTEGER): INTEGER;
VAR t: INTEGER;
BEGIN
  WHILE b # 0 DO t := a MOD b; a := b; b := t END;
  RETURN a
END Gcd;

PROCEDURE Largest(VAR v: ARRAY OF REAL): REAL;
VAR i: CARDINAL; m: REAL;
BEGIN
  m := v[0];
  FOR i := 1 TO HIGH(v) DO
    IF v[i] > m THEN m := v[i] END
  END;
  RETURN m
END Largest;

END Numbers.
