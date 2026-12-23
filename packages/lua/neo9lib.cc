// Lua に neo9 の gfx と snd を足す。関数の一覧は gfx.h と snd.h の表から自動で作る
extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}
#include <gfx.h>
#include <snd.h>
#include <tuple>
#include <vector>
#include <utility>
#include <type_traits>

template <class T> struct Arg {                      // 1 つの引数を Lua から取り出す
    T v;
    Arg(lua_State *L, int &i) {
        if constexpr (std::is_same_v<T, const char *>) v = luaL_checkstring(L, i++);
        else if constexpr (std::is_same_v<T, int>) v = lua_isboolean(L, i) ? lua_toboolean(L, i++) : (int)luaL_checknumber(L, i++);
        else v = (T)luaL_checknumber(L, i++);
    }
    T get() { return v; }
};
template <class E> struct Arr {                      // 数の表は配列にして渡す
    std::vector<E> b;
    E *get() { return b.data(); }
    Arr(lua_State *L, int &i) {
        luaL_checktype(L, i, LUA_TTABLE);
        for (int k = 1, n = luaL_len(L, i); k <= n; k++) { lua_geti(L, i, k); b.push_back(lua_tonumber(L, -1)); lua_pop(L, 1); }
        i++;
    }
};
template <> struct Arg<const double *> : Arr<double> { using Arr::Arr; };
template <> struct Arg<const float *> : Arr<float> { using Arr::Arr; };
template <> struct Arg<GEvent *> { GEvent e{}; Arg(lua_State *, int &) {} GEvent *get() { return &e; } };

template <class R, class... A> int call(lua_State *L, R (*f)(A...))
{
    int i = 1;
    // 点の表は、個数を省ける: gfx.poly({x1, y1, x2, y2, ...})
    if constexpr (sizeof...(A) == 2 && std::is_same_v<std::tuple_element_t<0, std::tuple<A..., void *, void *>>, const double *>)
        if (lua_gettop(L) == 1 && lua_istable(L, 1)) lua_pushinteger(L, luaL_len(L, 1) / 2);
    std::tuple<Arg<A>...> a{Arg<A>(L, i)...};
    return std::apply([&](auto &...x) -> int {
        if constexpr (std::is_void_v<R>) { f(x.get()...); return 0; }
        else {
            R r = f(x.get()...);
            if constexpr (std::is_pointer_v<R>) lua_pushinteger(L, (lua_Integer)(uintptr_t)r);
            else if constexpr (std::is_integral_v<R>) lua_pushinteger(L, r);
            else lua_pushnumber(L, r);
            if constexpr (sizeof...(A) == 1 && (std::is_same_v<A, GEvent *> && ...)) {   // event と wait: 種類 a b c を返す
                (([&] { lua_pop(L, 1); lua_pushinteger(L, x.e.type); lua_pushinteger(L, x.e.a); lua_pushinteger(L, x.e.b); lua_pushinteger(L, x.e.c); }()), ...);
                return 4;
            }
            return 1;
        }
    }, a);
}
#define G(r, n, a, c) {#n, [](lua_State *L) { return call(L, +[] a -> r { return gfx_##n c; }); }},
#define S(r, n, a, c) {#n, [](lua_State *L) { return call(L, +[] a -> r { return snd_##n c; }); }},
static const luaL_Reg gl[] = {GFX_LIST(G){0, 0}}, sl[] = {SND_LIST(S){0, 0}};

static int opengfx(lua_State *L)
{
    luaL_newlib(L, gl);
#define K(n) lua_pushinteger(L, K_##n); lua_setfield(L, -2, "K_" #n);
    K(ESC) K(SPACE) K(ENTER) K(LEFT) K(RIGHT) K(UP) K(DOWN) K(SHIFT) K(CTRL)
#define V(n) lua_pushinteger(L, EV_##n); lua_setfield(L, -2, "EV_" #n);
    V(KEY) V(KEYUP) V(CHAR) V(MOVE) V(DOWN) V(UP) V(WHEEL) V(CLOSE)
    return 1;
}
static int opensnd(lua_State *L) { luaL_newlib(L, sl); return 1; }
// lua.c の luaL_openlibs を、こちらに向けてある (-DluaL_openlibs=neo9_openlibs)
extern "C" void neo9_openlibs(lua_State *L)
{
    luaL_openlibs(L);
    luaL_requiref(L, "gfx", opengfx, 1); lua_pop(L, 1);
    luaL_requiref(L, "snd", opensnd, 1); lua_pop(L, 1);
}
