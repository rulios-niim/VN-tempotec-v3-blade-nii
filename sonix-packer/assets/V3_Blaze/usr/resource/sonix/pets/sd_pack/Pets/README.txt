TempoTec V3 Blaze - Animated Pixel Pets & Backgrounds (SD Card Pack)
====================================================================

ALL pixel pets & custom backgrounds live on the microSD card to save ROM & RAM!
Only the currently active pet and background are loaded into RAM while the Pet
screen is open, and all heap memory is freed immediately on exit.

Included animated characters (8 frames each: idle/walk/happy/sleep):
  - pikachu/pet.ini    (37x40 classic Pikachu)
  - doraemon/pet.ini   (37x40 Doraemon)
  - kanna/pet.ini      (48x48 Kanna Kamui high-detail)

--------------------------------------------------------------------
ADD YOUR OWN PET  (/Pets/<name>/)
--------------------------------------------------------------------
Option A: Multi-frame pet.ini
  [palette] with hex colors (_=transparent), plus any of:
    [art]             (single static frame)
    [art_idle_0..3]   (idle / blink)
    [art_walk_0..3]   (roaming walk cycle)
    [art_happy_0..3]  (music dance / petting)
    [art_sleep_0..3]  (sleeping)
  Any grid size up to 80x80 is supported (48x48 recommended for V3 Blaze).

Option B: PNG images / sprite sheets
  - Single image:      sprite.png  (or idle.png)
  - Horizontal strip:  idle.png, walk.png, happy.png, sleep.png
                       (when width >= height * 2, auto-sliced into 2..4 frames)
  - Numbered frames:   idle_0.png, idle_1.png, walk_0.png, walk_1.png ...

--------------------------------------------------------------------
STATIC & ANIMATED BACKGROUNDS  (/Pets/bg/)
--------------------------------------------------------------------
  1) Static image:     /Pets/bg/my_scene.png  (or .jpg/.jpeg)
  2) Horizontal strip: /Pets/bg/city_anim4.png  (2..6 equal-width frames)
  3) Folder animation: /Pets/bg/sakura_loop/
                         0.png, 1.png, 2.png, 3.png  (up to 6 frames)
                         bg.ini (optional): fps=4

Huong dan nhanh (Tieng Viet):
  - Bo pet tuy chinh vao /Pets/<ten>/ (pet.ini hoac PNG sprite sheet).
  - Bo nen tinh hoac nen dong vao /Pets/bg/ (anh tinh, *_anim4.png, hoac thu muc khung hinh).
  - Cham vao nen co de pet tu di bo den cho do! Cham vao pet de vuot ve.
