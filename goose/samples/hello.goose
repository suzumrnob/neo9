// Goose のいちばん小さい例。  goose hello.goose
import std;

struct Person { name: const u8[:], age: i32 }

fn main() {
    print("こんにちは、neo9");
    let people = [Person { "はな", 9 }, Person { "たろう", 12 }, Person { "ゆき", 7 }];
    var total = 0;
    for p in people {
        print(p.name, " さんは ", p.age, " 才");
        total += p.age;
    }
    print("平均 ", total as f64 / people.len, " 才");
}
