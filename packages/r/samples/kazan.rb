require "/h0/PKG/r/r.rb"
# R に入っている、ニュージーランドの火山 (マウンガファウ) の高さの表
R.plot3d("火山", xlab: "南北", ylab: "東西", zlab: "高さ") { |g| g.matrix("volcano") }
