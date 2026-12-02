CROBOTS 网页版 / CROBOTS for the web
====================================

**在浏览器里玩：<https://rose-mys.github.io/crobots-web/>**

用 C 语言写一个机器人的大脑，让它在战场上和别的机器人对打。这是 Tom Poindexter
1985 年写的 CROBOTS 原版代码，2026 年翻新：现代编译器（gcc / clang，C17 / C23）
下 0 警告，并编译成 WebAssembly 在浏览器里运行。规则全部来自原版 C 代码，
网页版和 Linux 版打出的对战逐帧相同。

Play it in your browser at the link above. This is Tom Poindexter's original
1985 CROBOTS, modernized in 2026 to build warning-free with today's compilers
and compiled to WebAssembly. Every game rule still comes from the original C
code; the web version plays exactly the same battles, frame by frame, as the
Linux build.

| 想做的事 | 命令（在 `src/` 里，Linux / WSL） |
|---|---|
| 终端版 | `make`，然后 `./crobots rook.r sniper.r counter.r rabbit.r` |
| 回归测试 | `make test`（需要 faketime） |
| 网页版 | `make web`（需要 emcc），然后打开 `web/index.html` |
| 网页版与 Linux 版逐帧对照 | `make web-test`（需要 node） |

本源码构建的网页可用「暂停 → 单步」每次走 30 个 CPU 周期；扫描点表示引擎报告的距离，虚线只标实际发射的炮弹。
机器人语言也支持 `//`、`bool`（等同于 `int`）、`true/false`、局部初值、语句间声明及 `for (int i = 0; …)`，见 `tests/cppstyle.r`。
`break;` 会跳出最内层 `while` 或 `for`，见 `tests/loop-break.r`；在循环外使用会编译报错。
变量仍按函数分配，不是完整 C++，没有类或数组。全局变量从零开始；需要其他值时，请在函数内赋值。

2026 年的改动见提交记录；原版文件和下面的原版说明都保留不变。
Distributed under the GNU General Public License, version 2 (see LICENSE).

----------------------------

CROBOTS
=======

Visit the CROBOTS web pages at [http://tpoindex.github.io/crobots/](http://tpoindex.github.io/crobots/)

----------------------------

This is the source code of the original CROBOTS game that I wrote in 1985, now
released under GPLv2.   

I probably will **not** be updating CROBOTS, so feel free to fork the code.

Original Readme
---------------

CROBOTS ("see-robots") is a game based on computer programming.
Unlike arcade type games which require human inputs controlling
some object, all strategy in CROBOTS must be complete before the
actual game begins.  Game strategy is condensed into a C language
program that you design and write.  Your program controls a robot
whose mission is to seek out, track, and destroy other robots,
each running different programs.  Each robot is equally equipped,
and up to four robots may compete at once.  CROBOTS is best
played among several people, each refining their own robot
program, then matching program against program.

CROBOTS consists of a C compiler, a virtual computer, and
battlefield display (text graphics only, monochrome or color).
The CROBOTS compiler accepts a limited (but useful) subset of
the C language.  The C robot programs are aided by hardware
functions to scan for opponents, start and stop drive mechanisms,
fire cannons, etc.  After the programs are compiled and loaded
into separate robots, the battle is observed.  Robots moving,
missiles flying and exploding, and certain status information are
displayed on the screen, in real-time.

CROBOTS is distributed under terms of the GNU General Public
License, version 2.


