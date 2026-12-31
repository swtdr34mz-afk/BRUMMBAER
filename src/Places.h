/* where things are in the window: written by tools/design/scene.py */
#pragma once
namespace places {
struct At { float x, y; };
inline constexpr At CAP[11] = { { 265.65f, 620.23f }, { 396.91f, 613.66f }, { 828.54f, 592.05f }, { 970.06f, 584.97f }, { 131.91f, 942.76f }, { 248.44f, 942.76f }, { 364.96f, 942.76f }, { 1135.04f, 942.76f }, { 1251.56f, 942.76f }, { 1368.09f, 942.76f }, { 686.99f, 599.14f } };
inline constexpr float CAPR[11] = { 29.36f, 29.36f, 29.34f, 31.06f, 27.80f, 27.80f, 27.80f, 27.80f, 27.80f, 27.80f, 29.35f };
inline constexpr At SLIDE0 = { 513.12f, 552.64f }, SLIDE1 = { 516.34f, 621.37f };
/* the strings: at the bridge, at the 12th fret, at the 5th */
inline constexpr At STR[4][3] = { { { 360.50f, 376.76f }, { 1185.99f, 339.67f }, { 1596.67f, 321.22f } }, { { 361.95f, 409.10f }, { 1187.64f, 369.32f }, { 1598.40f, 349.52f } }, { { 363.41f, 441.48f }, { 1189.29f, 398.98f }, { 1600.14f, 377.84f } }, { { 364.87f, 473.88f }, { 1190.95f, 428.67f }, { 1601.87f, 406.18f } } };
/* what shines: neck pickup, bridge pickup, the two openings */
inline constexpr int LIT[4][4] = { { 783, 295, 120, 216 }, { 584, 305, 120, 217 }, { 151, 141, 355, 188 }, { 161, 682, 259, 103 } };
}
