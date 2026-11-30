# awesucursor ✨

> your cursor, but actually cool.

![awesucursor demo](docs/demo.gif)

awesucursor is a lightweight, low-latency Windows cursor trail overlay with a clean tray app.

Pick a quick preset, or mix your own Circle / Trail / Dot combo and make it yours.

## What you get

- **Live tuning** — Tweak trail, ring, dot, opacity, blending, and runtime settings; changes apply instantly.
- **Tray life** — Launch opens settings, closing the window hides it to the tray, and the tray icon lets you toggle or exit.
- **Frame cap your way** — Monitor refresh rate, unlimited, or a custom 1–1000 FPS cap.

## How to use

0. Get [latest release](https://github.com/dphdmn/cursortrail/releases).
1. Run the exe.
2. It just works. 
(I hope it does)

## Notes and issues

This app is made entirely with AI, just for fun. Use at your own risk. Do whatever you want with it (see the [LICENSE](LICENSE)).

- Might not work in context menus, or recorded with OBS when only recording specific window, and other special cases. Might be fixable.

> [!WARNING]
> Might not restore the original Windows cursor if it crashes. That means you may not see your cursor if that happens.
> The easiest fix is to restart the app if possible.
> However, I've only noticed this while messing around during debugging, not during normal use.

## Build

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### Rights

All bundled cursor images remain the property of their original creators/owners.
Cursor/trail behavior inspired by public [osu!](https://github.com/ppy/osu) sources.
This project is not affiliated with osu!, ppy, or osuSkinner.

| Pack element | Creator | Source |
| --- | --- | --- |
| Cyan cursor | stu00608 | https://osuskinner.com/element/01m5jcj3x2zm64e1wzjqc7t6kh |
| Cyan middle | fghgf | https://osuskinner.com/element/01m5jbxghw3p085x4115tdvynh |
| Cyan trail | Vostok Sisters | https://osuskinner.com/element/01m5jcj0s76xh4x5zqnv3hyapj |
| Rose cursor | osuSkinner user | https://osuskinner.com/element/01m5jchqn9f98cq0c5d1mz1a39 |
| Rose middle | N a n a k o | https://osuskinner.com/element/01m5jbverk4nr4bswdax1gevyv |
| Rose trail | Karthy | https://osuskinner.com/element/01m5jchmd2rswyc75bjxe606m3 |
| Mono cursor | DDK RPK | https://osuskinner.com/element/01m5jchn1axm92aehx3q4a524g |
| Mono middle | Hydrox1 | https://osuskinner.com/element/01m5jbpxdee3jpstz9rgn91vwy |
| Mono trail | DDK RPK | https://osuskinner.com/element/01m5jchn1krgmq1pehj5jskbge |
| Gold cursor | Bakugou | https://osuskinner.com/element/01m5jcj4rxth19k24azhzdh9nn |
| Gold middle | mixed | https://osuskinner.com/element/01m5jbkctc4hpcfz3rkf0de647 |
| Gold trail | Hi | https://osuskinner.com/element/01m5jcj77q7m1c5amwpk8csnzw |
| Spook cursor | spook | https://osuskinner.com/element/01m5jchk0s5vk4ew3wqj9941cw |
| Spook middle | Raniemi | https://osuskinner.com/element/01m5jbrx9hpzcx0kz3he6s3ygy |
| Spook trail | Bakugou | https://osuskinner.com/element/01m5jcj4s3d0n0gcwat7pbwt61 |
| ArchieA7 cursor | ArchieA7 | https://osuskinner.com/element/01m5jch4gfq2xfh308a6k456j6 |
| ArchieA7 middle | Ayreth | https://osuskinner.com/element/01m5jbn0ehj5k4nztz3wfb97jg |
| ArchieA7 trail | remake by Pyorn | https://osuskinner.com/element/01m5jcgmn5704e3gd6p54jgm30 |
| Not Me Lo cursor | not me lo | https://osuskinner.com/element/01m5jcghm233f2pqbc9f1r4q76 |
| Not Me Lo middle | piska | https://osuskinner.com/element/01m5jbmj703s1a1b47s8fswt9c |
| Not Me Lo trail | kelinimo | https://osuskinner.com/element/01m5jces2hnfp72htn8m11xv6g |
| Nekokatzen cursor | Nekokatzen | https://osuskinner.com/element/01m5jcgbhvp15vhct2716k6bfv |
| Nekokatzen middle | Mayoler | https://osuskinner.com/element/01m5jbjkecghww21rncw2rgyxy |
| Nekokatzen trail | anonymous | https://osuskinner.com/element/01m5jcehbe1r7msjc92x1xv3kb |
| Kelinimo cursor | kelinimo | https://osuskinner.com/element/01m5jces2erk65n3n7rt0fn5kt |
| Kelinimo middle | Seouless Various Artists | https://osuskinner.com/element/01m5jbe62ye2w5q7n02mj3pnat |
| Kelinimo trail | dlwnstns99 Jums Kurume | https://osuskinner.com/element/01m5jce5p0hx7z8wwz6855zzax |
| FrozenPheonix cursor | FrozenPheonix | https://osuskinner.com/element/01m5jcepsa7nywcy62hkck42xe |
| FrozenPheonix middle | Toy Various Artists | https://osuskinner.com/element/01m5jbcm5vdpj45xrw2n8zgb6j |
| FrozenPheonix trail | NotChewyTheCat | https://osuskinner.com/element/01m5jcdwjvb6mx8f3ac47n9gaq |
| Shikima cursor | Shikima on osu | https://osuskinner.com/element/01m5jceb02hfek7x4nyj4421z7 |
| Shikima middle | Seouless Various Artists | https://osuskinner.com/element/01m5jbaaknjj59cxkvv09a4v99 |
| Shikima trail | anonymous | https://osuskinner.com/element/01m5jcdd3vte6qr9tkkg8ky808 |
| Kurume cursor | dlwnstns99 Jums Kurume | https://osuskinner.com/element/01m5jce5nw92y2q2yrqrg1ksk3 |
| Kurume middle | Lots of people | https://osuskinner.com/element/01m5jb78jcpqw7mxe0bz4xy2vg |
| Kurume trail | asuasuyura | https://osuskinner.com/element/01m5jcd9cq3vetsn3arshetspf |
| Hookiezi cursor | Hookiezi | https://osuskinner.com/element/01m5jcdz998x6c5shq7c34rase |
| Hookiezi middle | Clarity | https://osuskinner.com/element/01m5jb78a0scpwv46zbbvzq1dh |
| Hookiezi trail | anonymous | https://osuskinner.com/element/01m5jcczghd3yez7zwht15at9n |
| NotChewyTheCat cursor | NotChewyTheCat | https://osuskinner.com/element/01m5jcdwjszjf4y1d8nw6xadpd |
| NotChewyTheCat middle | anonymous | https://osuskinner.com/element/01m5jb6ymn96bq5q6s7pfys8s5 |
| NotChewyTheCat trail | dlwnstns99 | https://osuskinner.com/element/01m5jccmqtft84k228ckygq7m0 |
| Asenne cursor | Asenne | https://osuskinner.com/element/01m5jcdaps6251800n8ryerhe2 |
| Asenne middle | A M | https://osuskinner.com/element/01m5jb6aq0aq3cmqkbdexmwqfa |
| Asenne trail | cieu sagwayaya megatron is bad silence037 | https://osuskinner.com/element/01m5jccgk57nj84g1h35hgvey3 |
| Willy cursor | Willy | https://osuskinner.com/element/01m5jcdabjtec8gp0b0be99wbn |
| Willy middle | atturbo555 | https://osuskinner.com/element/01m5jb5c7zywcxmf9y3jth770a |
| Willy trail | Pyjama Miko | https://osuskinner.com/element/01m5jcbv2mzjy5j4tmm54nejhq |
| Atturbo555 cursor | atturbo555 | https://osuskinner.com/element/01m5jcd6n2k1whd2a9k80ac8bt |
| Atturbo555 middle | pasi123567 | https://osuskinner.com/element/01m5jb4v8a7jgm02g3215psaxm |
| Atturbo555 trail | anonymous | https://osuskinner.com/element/01m5jc8d8rqs393jmptnnn7mp2 |
| Recia cursor | Recia | https://osuskinner.com/element/01m5jcd1gt3tg4chsq1nqz217e |
| Recia middle | anonymous | https://osuskinner.com/element/01m5jb447pa2xq6dha8ry2htje |
| Recia trail | Azur33 | https://osuskinner.com/element/01m5jc7mkg12jawabvzykbv1k2 |
| Anonymous Ring cursor | anonymous | https://osuskinner.com/element/01m5jcehbb40w96dt4wmq4a4m7 |
| Anonymous Ring middle | Trigger | https://osuskinner.com/element/01m5jb438m3ya7nds1364rabrf |
| Anonymous Ring trail | anonymous | https://osuskinner.com/element/01m5jc6j0ky3zjk15n5p34p693 |
| Rabidpan cursor | anonymous | https://osuskinner.com/element/01m5jcdd3sgz2gyg32wtkpzqrd |
| Rabidpan middle | Karthy | https://osuskinner.com/element/01m5jb3bgdch31b7m8tjrym3kb |
| Rabidpan trail | rabidpan | https://osuskinner.com/element/01m5jc56czzr74hvhg48aw2wwq |

## License

[MIT License](LICENSE)
