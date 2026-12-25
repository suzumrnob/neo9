# run: prove -v price_test.rb
# テストの見本。price.rb の with_tax を確かめる
require "testing"
require "/h0/PKG/mruby/samples/price"   # 自分のプログラムでは  require_relative "../price"  のように書く

describe "with_tax" do
  it "10 % を足す" do
    expect(with_tax(1000)).to eq 1100
  end

  it "税率を変えられる" do
    expect(with_tax(1000, 8)).to eq 1080
  end

  it "マイナスの値段は断る" do
    expect { with_tax(-1) }.to raise_error(ArgumentError)
  end
end
