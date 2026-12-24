// @name@: 端末に文字を出すプログラムのひな型。  goose @name@.goose
import std;

struct Item { name: const u8[:], price: i64 }

fn total(items: const Item[:]) -> i64 {
    var sum = 0;
    for i in items { sum += i.price; }
    return sum;
}

fn main() {
    let items = [Item { "りんご", 120 }, Item { "パン", 180 }, Item { "牛乳", 210 }];
    for i in items { print(i.name, "  ", i.price, " 円"); }
    print("合計  ", total(items), " 円");
}
