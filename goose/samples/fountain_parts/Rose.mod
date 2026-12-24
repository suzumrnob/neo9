IMPLEMENTATION MODULE Rose;
(* fountain.goose の部品 (Modula-2): バラ曲線の上の点。答えは VAR の引数に入れる *)
(* run: copy /h0/PKG/goose/samples/fountain_parts/Rose.def Rose.def ; m2 Rose.mod ; copy Rose /h0/CMDS/Rose ; goose /h0/PKG/goose/samples/fountain.goose *)
FROM MathLib0 IMPORT sin, cos;

PROCEDURE Point(petals, t: REAL; VAR x, y: REAL);
VAR r: REAL;
BEGIN
  r := cos(petals * t);
  x := r * cos(t);
  y := r * sin(t)
END Point;

END Rose.
