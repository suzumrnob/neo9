# run: mruby nami.rb
# 端末からは  mruby /h0/PKG/r/samples/nami.rb
# 式から面を描く。これは R を使わないので、ネットにつながっていなくても動く
require "/h0/PKG/r/r.rb"
R.plot3d("水の輪") do |g|
  g.surface(-10..10, -10..10) { |x, y| r = Math.sqrt(x * x + y * y); r < 1e-9 ? 1 : Math.sin(r) / r }
end
