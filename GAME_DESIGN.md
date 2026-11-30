<!--
  GAME_DESIGN.md — Tài liệu thiết kế chính thức của dự án.
  Phần thân (mục 1 → 32) là bản sao NGUYÊN VĂN Master Prompt do chủ dự án cung cấp ngày 2026-11-26.
  Không lược bỏ, không viết lại, không thay đổi yêu cầu trong phần này.
  Mọi thay đổi thiết kế về sau phải được chủ dự án đồng ý và ghi vào mục "Design Change Log" ở cuối file.
  Phụ lục A (cuối file) chỉ là ghi chú phân tích — KHÔNG phải yêu cầu và không ghi đè nội dung gốc.
-->

> **Trạng thái:** Official reference — v1.3 (2026-11-26) — gồm Master Prompt + Design Update 1
> **Tên game chính thức:** **ELYMON** — mọi chỗ ghi "ELEMORA" trong phần nguyên văn bên dưới được hiểu là ELYMON (xem Design Change Log).
> **Nguồn:** Master Prompt — ELEMORA Game Development (bản gốc, giữ nguyên văn bên dưới)

# MASTER PROMPT — ELEMORA GAME DEVELOPMENT

## 1. Vai trò và mục tiêu

Hãy đóng vai một Senior C++ Game Developer, Game Designer và Technical Artist có kinh nghiệm phát triển game 2D bằng raylib.

Tôi muốn bạn xây dựng một tựa game có tên **ELEMORA**, một game 2D top-down open-world survival RPG, lấy cảm hứng từ:

- Taming.io: phong cách đồ họa, góc nhìn, thế giới mở, thu thập tài nguyên và pet đồng hành.
- Minecraft: hệ thống công cụ, vũ khí và các bậc trang bị.
- League of Legends: hệ thống kỹ năng, điều khiển pet, hiệu ứng nguyên tố, cooldown và hiển thị phạm vi kỹ năng.

Game phải có bản sắc riêng, không sao chép trực tiếp sprite, source code, giao diện hoặc tài nguyên có bản quyền từ các game trên.

**Game name:** ELEMORA

**Tagline:** Explore. Survive. Evolve.

---

## 2. Yêu cầu kỹ thuật

Sử dụng các công nghệ sau:

- Programming Language: C++17.
- Game Framework: raylib.
- Build System: CMake.
- IDE: Visual Studio Code.
- Platform: Windows PC.
- Game Mode: Single-player Offline.
- Target Performance: ổn định ở 60 FPS trở lên trên máy phù hợp.
- Default Resolution: 1920 × 1080.
- Hỗ trợ thay đổi kích thước cửa sổ và fullscreen.
- Save System: JSON, có thể sử dụng nlohmann/json.
- Version Control: Git.

**Yêu cầu ngôn ngữ:**

Toàn bộ nội dung hiển thị trong game phải bằng tiếng Anh, bao gồm:

- Main Menu.
- Settings.
- HUD.
- Pet Shop.
- Pet Collection.
- Skill Names.
- Skill Descriptions.
- Item Names.
- Notifications.
- Death Screen.
- Boss Names.
- Tooltips.
- Error Messages.

Tên biến, class, function, file và comment trong source code nên sử dụng tiếng Anh.

Không sử dụng SDL2, Unity, Unreal Engine hoặc Godot.

---

## 3. Phong cách đồ họa

Thiết kế đồ họa theo phong cách 2D Top-down Cartoon Vector, tương tự cảm giác thị giác của Taming.io.

Yêu cầu:

- Nhân vật có hình dáng tròn, đơn giản và dễ nhận diện.
- Viền ngoài dày, màu tối.
- Màu sắc tươi sáng nhưng hài hòa.
- Không sử dụng Pixel Art.
- Không sử dụng đồ họa 3D.
- Không sử dụng emoji làm sprite chính thức.
- Cây cối, đá, bụi cỏ và môi trường có hình khối cách điệu.
- Có bóng đổ nhẹ dưới nhân vật, pet, quái vật và cây cối.
- Pet có ngoại hình dễ thương nhưng trở nên uy nghiêm hơn khi tiến hóa.
- Các nguyên tố có màu sắc và hiệu ứng nhận diện riêng.
- Camera chuyển động mượt mà theo Player.
- Các animation và hiệu ứng kỹ năng phải có cảm giác tự nhiên, rõ ràng.

Thiết kế sprite nhân vật theo từng thành phần độc lập:

- Body.
- Left Hand.
- Right Hand.
- Equipped Tool.
- Shadow.

Nhân vật có thể xoay theo vị trí chuột.

Nếu chưa có asset chính thức, hãy sử dụng procedural graphics hoặc sprite placeholder có thiết kế đẹp và đồng nhất. Không để việc thiếu asset khiến project không thể chạy.

Thiết kế Asset Manager để có thể thay thế placeholder bằng PNG nền trong suốt sau này mà không phải thay đổi gameplay logic.

---

## 4. Gameplay tổng thể

Game là single-player offline, trong đó người chơi điều khiển một nhân vật chính và một pet nguyên tố.

Vòng lặp gameplay:

Explore → Gather Resources → Craft Equipment → Fight Monsters → Gain EXP → Level Up → Upgrade Equipment → Evolve Pet → Defeat Bosses.

Người chơi được tự do:

- Di chuyển xung quanh bản đồ.
- Thu thập gỗ và đá.
- Chế tạo công cụ gỗ.
- Đánh quái vật.
- Đánh boss.
- Tích lũy EXP.
- Tăng cấp nhân vật.
- Nâng cấp trang bị.
- Nâng cấp và tiến hóa pet.
- Kiếm Gold.
- Mua pet mới.
- Mở khóa nguyên tố mới.
- Chuyển đổi pet trong quá trình chơi.

Mục tiêu cuối cùng là đạt Level 50, sở hữu trang bị kim cương, phát triển pet thần thoại và đánh bại boss cuối cùng.

Không triển khai các tính năng sau trong phiên bản hiện tại:

- Multiplayer.
- NPC.
- Quest System.
- World Events.
- Base Building.
- Hunger System.
- Skill Tree.
- Trading System.
- Equipment Durability.
- Mining Iron, Gold hoặc Diamond ores.
- Hệ thống nhiệm vụ cốt truyện.

Tuy nhiên, kiến trúc code cần đủ linh hoạt để có thể mở rộng trong tương lai.

---

## 5. World System

Tạo một thế giới mở 2D với kích thước ban đầu khoảng 6000 × 6000 world units.

Bản đồ bao gồm:

- Green Forest.
- Stone Highlands.
- Azure Coast.
- Frozen Peaks.
- Thunder Plains.
- Toxic Swamp.
- Volcanic Lands.

Green Forest là khu vực khởi đầu.

Mỗi khu vực có màu sắc, cây cối, đá, quái vật và độ khó riêng.

Yêu cầu kỹ thuật:

- Camera2D sử dụng raylib.
- Camera smoothing.
- World boundary.
- Circle-based collision detection.
- Spatial partitioning hoặc spatial grid nếu cần.
- Chỉ render những đối tượng nằm trong hoặc gần vùng nhìn thấy của camera.
- Resource respawn.
- Enemy respawn.
- Boss spawn location.
- Không để cây, đá, quái vật và boss xuất hiện chồng lên nhau.
- Player và pet không được đi xuyên vật thể có collision.

Ưu tiên triển khai Green Forest hoàn chỉnh trước, sau đó mới mở rộng các biome khác.

---

## 6. Player System

Player có các thông số:

- Level.
- Experience.
- Current HP.
- Maximum HP.
- Attack Damage.
- Defense.
- Movement Speed.
- Attack Speed.
- Equipped Tool.
- Gold.
- Wood.
- Stone.
- Elemental Shards.
- Boss Cores.

Player bắt đầu tại Level 1 với hai bàn tay trắng.

Max Level là 50.

Player nhận EXP thông qua:

- Thu thập gỗ.
- Thu thập đá.
- Đánh bại quái vật.
- Đánh bại boss.

Công thức EXP thử nghiệm:

EXPRequired = round(100 × pow(Level, 1.5))

Cho phép thay đổi công thức và các chỉ số thông qua configuration hoặc data files mà không phải sửa nhiều source code.

Khi Player lên level:

- Maximum HP tăng.
- Attack Damage tăng.
- Defense tăng.
- Trang bị được nâng cấp nếu đạt đủ level.
- Pet đang hoạt động nhận tiến độ phát triển tương ứng.
- Hiển thị hiệu ứng Level Up.
- Phát âm thanh Level Up.

---

## 7. Equipment System

Lấy cảm hứng từ Minecraft nhưng đơn giản hóa cơ chế nâng cấp.

Có ba loại trang bị chính:

- Sword: dùng để chiến đấu.
- Axe: dùng để thu thập gỗ.
- Pickaxe: dùng để thu thập đá.

Ban đầu Player sử dụng tay không để thu thập gỗ từ những khúc gỗ hoặc cây trong rừng.

Công thức chế tạo ban đầu đề xuất:

- Wooden Sword: 20 Wood.
- Wooden Axe: 30 Wood.
- Wooden Pickaxe: 25 Wood.

Sau khi chế tạo công cụ gỗ, trang bị tự động nâng cấp theo level.

| Player Level | Equipment Tier | Sword Damage | Axe Gathering | Pickaxe Gathering |
|---|---|---|---|---|
| 1–9 | Wooden | 15 | 3 | 2 |
| 10–19 | Stone | 25 | 5 | 4 |
| 20–29 | Iron | 40 | 8 | 7 |
| 30–49 | Golden | 60 | 12 | 10 |
| 50 | Diamond | 100 | 18 | 15 |

Tay không có Damage = 5 và Wood Gathering = 1.

Gathering là số lượng tài nguyên thu được sau mỗi lần khai thác thành công.

Không yêu cầu người chơi đi tìm quặng sắt, vàng hoặc kim cương.

Chỉ những công cụ đã chế tạo mới được tự động nâng cấp. Nếu người chơi chưa sở hữu một công cụ, không được tự động cấp miễn phí công cụ đó khi lên level.

Thiết kế sprite riêng cho từng loại công cụ và từng Equipment Tier.

Mỗi công cụ cần có animation sử dụng riêng.

---

## 8. Controls

Hệ thống điều khiển phải hỗ trợ:

| Input | Action |
|---|---|
| W | Move Up |
| A | Move Left |
| S | Move Down |
| D | Move Right |
| Mouse Movement | Aim / Rotate Player |
| Left Mouse Button | Use Equipped Tool / Attack |
| Right Mouse Button on Ground | Command Pet to Move |
| Right Mouse Button on Enemy | Command Pet to Attack |
| Q | Pet Skill 1 |
| E | Pet Skill 2 |
| F | Pet Skill 3 |
| R | Pet Ultimate |
| Space | Recall Pet |
| 1 | Select Sword |
| 2 | Select Axe |
| 3 | Select Pickaxe |
| 4 | Select Bare Hands |
| TAB | Player and Pet Statistics |
| P | Pet Collection |
| C | Crafting Menu |
| M | World Map |
| ESC | Pause Menu |

Chuẩn hóa vector di chuyển chéo để Player không di chuyển nhanh hơn khi nhấn hai phím WASD cùng lúc.

Sử dụng Delta Time để chuyển động không phụ thuộc FPS.

Phải chuyển đổi chính xác mouse screen position sang world position bằng GetScreenToWorld2D.

---

## 9. Pet System

Đây là tính năng quan trọng nhất của ELEMORA.

Mỗi người chơi chỉ có thể sử dụng **một pet tại một thời điểm**.

Khi bắt đầu New Game, hiển thị màn hình chọn một trong sáu Starter Pets:

- Red Fox — Fire.
- Snowy Owl — Ice.
- Otter — Water.
- Pangolin — Earth.
- Cheetah — Lightning.
- Cobra — Poison.

Mỗi pet có:

- Unique ID.
- Name.
- Element.
- Evolution Stage.
- Level.
- EXP.
- HP.
- ATK.
- DEF.
- Movement Speed.
- Attack Speed.
- Attack Range.
- Healing Rating.
- Control Rating.
- Basic Attack.
- Passive Ability.
- Q Ability.
- E Ability.
- F Ability.
- R Ultimate.
- Individual Skill Cooldowns.
- Ownership Status.

Healing Rating và Control Rating chỉ là chỉ số đánh giá tổng quan để hiển thị trong Pet Information. Hiệu ứng hồi máu và khống chế thực tế phải sử dụng thông số riêng của từng kỹ năng.

### Pet Evolution

- Level 1–19: Basic.
- Level 20–39: Awakened.
- Level 40–50: Mythical.

Awakened giữ nguyên loài động vật cơ bản nhưng thay đổi ngoại hình, tăng chỉ số và hiệu ứng nguyên tố.

Mythical biến đổi thành sinh vật thần thoại, nâng cấp bộ kỹ năng và mở khóa Ultimate.

Pet mới phải bắt đầu từ Level 1, kể cả khi Player đã đạt Level 50.

Pet nhận EXP riêng khi đang được sử dụng. Tiến hóa phụ thuộc level của chính pet.

Khi Player chết, tất cả pet đã sở hữu vẫn giữ level, EXP, kỹ năng và bậc tiến hóa.

---

## 10. Elemental System

Có sáu nguyên tố cơ bản và sáu nguyên tố thần thoại tương ứng.

| Basic Element | Mythical Element | Main Role |
|---|---|---|
| Fire | Magma | Damage / Burn |
| Ice | Glacial | Crowd Control |
| Water | Tidal | Healing / Support |
| Earth | Quake | Tank / Farming |
| Lightning | Thunder | Mobility / Burst |
| Poison | Blight | Damage over Time / Debuff |

Màu sắc nhận diện:

- Fire: Orange, Red.
- Ice: Cyan, Light Blue, White.
- Water: Blue, Turquoise.
- Earth: Brown, Beige, Green.
- Lightning: Yellow, Gold.
- Poison: Purple, Toxic Green.
- Magma: Bright Orange, Dark Red, Charcoal.
- Glacial: Ice Blue, White, Deep Blue.
- Tidal: Ocean Blue, Aqua.
- Quake: Dark Brown, Stone Gray, Gold.
- Thunder: Golden Yellow, White, Purple.
- Blight: Deep Purple, Acid Green, Black.

---

## 11. Pet Database — Basic Pets

Tạo đầy đủ 24 Basic Pets, mỗi nguyên tố có bốn pet.

Các thông số sau áp dụng tại Level 1.

AS là số lần đánh thường mỗi giây. MS và Range sử dụng world units.

| Pet | Element | HP | ATK | DEF | MS | AS | Range | Heal | CC | Price |
|---|---|---|---|---|---|---|---|---|---|---|
| Red Fox | Fire | 110 | 18 | 8 | 230 | 1.2 | 180 | 1 | 3 | Starter |
| Flame Wolf | Fire | 140 | 22 | 10 | 250 | 1.4 | 60 | 1 | 3 | 3500 |
| Ember Beetle | Fire | 180 | 15 | 22 | 160 | 0.8 | 140 | 1 | 5 | 5000 |
| Blaze Viper | Fire | 90 | 20 | 5 | 220 | 1.1 | 200 | 1 | 4 | 7000 |
| Snowy Owl | Ice | 100 | 13 | 7 | 210 | 1.0 | 240 | 1 | 10 | Starter |
| Frost Fox | Ice | 115 | 16 | 9 | 250 | 1.2 | 160 | 1 | 8 | 3500 |
| Polar Bear | Ice | 220 | 18 | 23 | 150 | 0.7 | 65 | 1 | 9 | 5000 |
| Ice Penguin | Ice | 135 | 12 | 13 | 185 | 1.3 | 180 | 2 | 10 | 7000 |
| Otter | Water | 120 | 8 | 10 | 220 | 1.0 | 180 | 10 | 4 | Starter |
| Aqua Beaver | Water | 160 | 10 | 16 | 180 | 0.9 | 140 | 8 | 5 | 3500 |
| Aqua Turtle | Water | 230 | 7 | 26 | 140 | 0.7 | 120 | 7 | 5 | 5000 |
| Tidal Dolphin | Water | 100 | 14 | 6 | 265 | 1.3 | 220 | 9 | 6 | 7000 |
| Pangolin | Earth | 200 | 12 | 25 | 160 | 0.8 | 100 | 3 | 7 | Starter |
| Armadillo | Earth | 250 | 10 | 30 | 145 | 0.7 | 60 | 3 | 6 | 3500 |
| Stone Boar | Earth | 180 | 22 | 18 | 215 | 1.0 | 60 | 1 | 8 | 5000 |
| Earth Mole | Earth | 145 | 14 | 15 | 200 | 1.1 | 160 | 2 | 7 | 7000 |
| Cheetah | Lightning | 100 | 17 | 6 | 320 | 1.8 | 60 | 1 | 6 | Starter |
| Volt Antelope | Lightning | 115 | 13 | 9 | 300 | 1.4 | 120 | 1 | 5 | 3500 |
| Storm Falcon | Lightning | 85 | 22 | 4 | 285 | 1.5 | 220 | 1 | 7 | 5000 |
| Volt Eagle | Lightning | 120 | 20 | 7 | 260 | 1.2 | 250 | 1 | 8 | 7000 |
| Cobra | Poison | 100 | 16 | 7 | 210 | 1.1 | 200 | 1 | 8 | Starter |
| Venom Scorpion | Poison | 165 | 20 | 18 | 185 | 1.0 | 65 | 1 | 6 | 3500 |
| Toxic Frog | Poison | 115 | 12 | 9 | 230 | 1.3 | 220 | 1 | 9 | 5000 |
| Venom Spider | Poison | 95 | 18 | 6 | 245 | 1.4 | 180 | 1 | 10 | 7000 |

Tất cả chỉ số phải được lưu trong JSON data files để dễ cân bằng.

Giá pet sử dụng Gold kiếm được trong game. Không sử dụng tiền thật.

---

## 12. Basic Pet Skill Database

Mỗi pet có AA, P, Q, E, F. Ultimate R được mở khóa khi tiến hóa Mythical.

### FIRE

**Red Fox**

- AA — Flame Shot: bắn cầu lửa nhỏ.
- P — Burning Touch: đòn đánh thường áp dụng Burn.
- Q — Fireball: phóng cầu lửa theo hướng chuột.
- E — Flame Wave: tạo luồng lửa hình nón.
- F — Blazing Dash: lướt ngắn và để lại vệt lửa.

**Flame Wolf**

- AA — Flame Bite: đánh cận chiến.
- P — Fire Hunt: tăng tốc đánh khi liên tục đánh cùng mục tiêu.
- Q — Burning Pounce: nhảy tới quái được chọn.
- E — Flame Howl: tăng ATK của Player và Pet.
- F — Wildfire: tạo vòng lửa di chuyển theo pet.

**Ember Beetle**

- AA — Ember Spit: phóng đốm lửa.
- P — Heated Shell: quái đánh pet nhận Burn.
- Q — Molten Burst: phóng cụm lửa phát nổ.
- E — Ember Armor: tạo lá chắn.
- F — Heat Pulse: phát ra vòng nhiệt quanh pet.

**Blaze Viper**

- AA — Ember Fang: bắn tia lửa.
- P — Scorching Mark: Burn tích lũy tối đa ba lần.
- Q — Flame Stream: phóng luồng lửa.
- E — Burning Zone: tạo vùng lửa tồn tại trong thời gian ngắn.
- F — Heat Trap: tạo vùng lửa làm chậm quái.

### ICE

**Snowy Owl**

- AA — Frost Feather: bắn lông vũ băng.
- P — Chilling Touch: đòn đánh thường gây Slow.
- Q — Ice Shard: phóng tinh thể băng.
- E — Frost Wind: luồng khí lạnh hình nón.
- F — Frozen Field: tạo vùng băng làm chậm.

**Frost Fox**

- AA — Ice Fang: phóng mảnh băng.
- P — Cold Trail: để lại vệt băng.
- Q — Frost Dash: lướt nhanh.
- E — Crystal Orb: phóng quả cầu băng.
- F — Snow Mirage: tạo bóng ảo đánh lạc hướng quái.

**Polar Bear**

- AA — Frozen Claw: đánh cận chiến.
- P — Thick Fur: giảm sát thương nhận vào.
- Q — Ice Slam: chấn động băng quanh pet.
- E — Glacier Shield: tạo lá chắn cho Player.
- F — Avalanche: tạo sóng tuyết đẩy lùi quái.

**Ice Penguin**

- AA — Snowball: ném cầu tuyết.
- P — Slippery: tăng tốc khi ở trên vùng băng.
- Q — Ice Slide: trượt tới vị trí chỉ định.
- E — Snowstorm: tạo bão tuyết.
- F — Frozen Bubble: trói chân mục tiêu.

### WATER

**Otter**

- AA — Water Bubble: bắn bong bóng nước.
- P — Healing Spring: hồi HP cho Player theo thời gian.
- Q — Aqua Shot: phóng cầu nước.
- E — Healing Wave: hồi máu trực tiếp.
- F — Bubble Shield: tạo lá chắn hấp thụ sát thương.

**Aqua Beaver**

- AA — Water Splash: bắn tia nước.
- P — River Builder: tăng hiệu suất farm gỗ 10%.
- Q — Aqua Pulse: tạo sóng nước.
- E — Water Barrier: tạo vùng giảm sát thương.
- F — Restoring Pond: tạo hồ nước hồi phục.

**Aqua Turtle**

- AA — Bubble Cannon: bắn cầu nước.
- P — Guardian Shell: tăng DEF cho Player ở gần.
- Q — Shell Spin: xoay tạo sóng nước.
- E — Protective Dome: tạo mái vòm bảo vệ.
- F — Life Current: hồi HP theo thời gian cho Player và Pet.

**Tidal Dolphin**

- AA — Aqua Dart: bắn tia nước nhanh.
- P — Flowing Energy: tăng tốc chạy cho Player.
- Q — Water Jet: phóng tia nước tầm xa.
- E — Healing Current: hồi HP và tăng tốc.
- F — Tidal Push: tạo sóng đẩy lùi.

### EARTH

**Pangolin**

- AA — Stone Toss: ném đá.
- P — Stone Scales: tăng giáp Player khi ở gần.
- Q — Boulder Shot: phóng tảng đá.
- E — Earth Armor: tạo lớp giáp tạm thời.
- F — Seismic Pulse: gây chấn động và choáng nhẹ.

**Armadillo**

- AA — Rock Bash: đánh cận chiến.
- P — Iron Shell: giảm sát thương nhận vào 15%.
- Q — Rolling Stone: cuộn tròn di chuyển.
- E — Fortress: tăng DEF.
- F — Guardian Wall: tạo tường đá tạm thời.

**Stone Boar**

- AA — Stone Tusk: đánh cận chiến.
- P — Momentum: tăng ATK sau khi di chuyển.
- Q — Earth Charge: lao tới quái.
- E — Ground Stomp: làm chậm quái.
- F — Rock Breaker: hỗ trợ farm đá.

**Earth Mole**

- AA — Pebble Shot: ném đá nhỏ.
- P — Master Miner: tăng hiệu suất farm đá 25%.
- Q — Burrow: di chuyển dưới đất.
- E — Rock Spike: tạo cột đá.
- F — Mining Pulse: hỗ trợ khai thác đá trong phạm vi.

### LIGHTNING

**Cheetah**

- AA — Electric Claw: đánh thường có hiệu ứng điện.
- P — Lightning Speed: tăng Movement Speed của Player 10% khi ở gần.
- Q — Thunder Dash: lướt tới vị trí chuột.
- E — Chain Lightning: tia điện nảy giữa các quái.
- F — Overcharge: tăng tốc chạy và tốc đánh.

**Volt Antelope**

- AA — Spark: bắn tia điện.
- P — Wind Runner: tăng tốc ngoài giao tranh.
- Q — Flash Step: dịch chuyển ngắn.
- E — Electric Horn: tia điện gây choáng nhẹ.
- F — Speed Aura: tăng tốc Player và Pet.

**Storm Falcon**

- AA — Thunder Feather: bắn lông vũ điện.
- P — Storm Hunter: tăng ATK với quái bị choáng.
- Q — Lightning Dive: lao tới quái.
- E — Volt Strike: gọi tia sét.
- F — Electric Field: tạo vùng điện.

**Volt Eagle**

- AA — Storm Bolt: bắn tia điện tầm xa.
- P — Static Charge: mỗi đòn đánh thứ ba gây thêm sát thương.
- Q — Thunder Orb: bắn quả cầu điện.
- E — Lightning Beam: phóng tia điện.
- F — Storm Cage: tạo vùng điện làm chậm.

### POISON

**Cobra**

- AA — Venom Shot: bắn cầu độc phép thuật.
- P — Toxic Touch: đánh thường áp dụng Poison.
- Q — Poison Orb: phóng cầu độc.
- E — Toxic Pool: tạo vùng độc làm chậm.
- F — Venom Curse: giảm khả năng hồi phục của quái.

**Venom Scorpion**

- AA — Venom Sting: đánh cận chiến.
- P — Toxic Armor: quái đánh pet nhận Poison.
- Q — Stinger Strike: đòn đánh nguyên tố.
- E — Toxic Shell: tạo lá chắn và tăng DEF.
- F — Venom Pulse: tạo vòng độc.

**Toxic Frog**

- AA — Toxic Bubble: bắn bong bóng độc.
- P — Toxic Trail: để lại vùng độc.
- Q — Poison Leap: nhảy tới vị trí chuột.
- E — Toxic Rain: tạo mưa năng lượng độc.
- F — Silence Pond: tạo vùng câm lặng.

**Venom Spider**

- AA — Venom Thread: bắn tơ phép thuật.
- P — Web Hunter: tăng ATK với quái bị trói.
- Q — Toxic Web: trói chân quái.
- E — Poison Cloud: tạo đám mây độc.
- F — Venom Trap: tạo vùng làm chậm.

---

## 13. Mythical Evolution Database

Tại Level 40, mỗi Basic Pet tiến hóa thành một Mythical Pet tương ứng.

| Basic Pet | Mythical Pet | Mythical Element |
|---|---|---|
| Red Fox | Phoenix | Magma |
| Flame Wolf | Fire Kirin | Magma |
| Ember Beetle | Magma Salamander | Magma |
| Blaze Viper | Inferno Dragon | Magma |
| Snowy Owl | Frost Dragon | Glacial |
| Frost Fox | Ice Kirin | Glacial |
| Polar Bear | Frost Sabertooth | Glacial |
| Ice Penguin | Frost Wyrm | Glacial |
| Otter | Leviathan | Tidal |
| Aqua Beaver | Water Dragon | Tidal |
| Aqua Turtle | Abyssal Nereid | Tidal |
| Tidal Dolphin | Hippocampus | Tidal |
| Pangolin | Behemoth | Quake |
| Armadillo | Ancient Golem | Quake |
| Stone Boar | Earth Kirin | Quake |
| Earth Mole | Earth Basilisk | Quake |
| Cheetah | Raiju | Thunder |
| Volt Antelope | Thunder Kirin | Thunder |
| Storm Falcon | Thunderbird | Thunder |
| Volt Eagle | Thunder Dragon | Thunder |
| Cobra | Hydra | Blight |
| Venom Scorpion | Manticore | Blight |
| Toxic Frog | Venom Basilisk | Blight |
| Venom Spider | Abyssal Serpent | Blight |

### Mythical Pet Statistics — Level 40

| Pet | HP | ATK | DEF | MS | AS | Range | Heal | CC |
|---|---|---|---|---|---|---|---|---|
| Phoenix | 950 | 145 | 45 | 270 | 1.5 | 250 | 3 | 6 |
| Fire Kirin | 1150 | 165 | 65 | 290 | 1.8 | 80 | 1 | 6 |
| Magma Salamander | 1500 | 115 | 125 | 190 | 1.0 | 200 | 2 | 8 |
| Inferno Dragon | 850 | 175 | 35 | 255 | 1.3 | 300 | 1 | 7 |
| Frost Dragon | 900 | 110 | 45 | 240 | 1.2 | 320 | 1 | 15 |
| Ice Kirin | 1000 | 130 | 55 | 290 | 1.5 | 200 | 1 | 13 |
| Frost Sabertooth | 1800 | 145 | 140 | 185 | 0.9 | 85 | 1 | 14 |
| Frost Wyrm | 1100 | 95 | 75 | 220 | 1.6 | 260 | 3 | 15 |
| Leviathan | 1200 | 65 | 75 | 260 | 1.2 | 260 | 15 | 8 |
| Water Dragon | 1350 | 90 | 95 | 225 | 1.1 | 220 | 13 | 10 |
| Abyssal Nereid | 1850 | 60 | 150 | 175 | 0.9 | 180 | 12 | 9 |
| Hippocampus | 900 | 110 | 40 | 305 | 1.6 | 300 | 14 | 11 |
| Behemoth | 1800 | 115 | 145 | 190 | 1.0 | 160 | 4 | 12 |
| Ancient Golem | 2200 | 90 | 180 | 165 | 0.9 | 80 | 4 | 11 |
| Earth Kirin | 1500 | 160 | 110 | 255 | 1.3 | 85 | 1 | 14 |
| Earth Basilisk | 1200 | 120 | 95 | 235 | 1.4 | 220 | 3 | 12 |
| Raiju | 850 | 155 | 35 | 380 | 2.3 | 85 | 1 | 10 |
| Thunder Kirin | 950 | 120 | 55 | 360 | 1.8 | 180 | 1 | 9 |
| Thunderbird | 750 | 185 | 25 | 340 | 1.9 | 300 | 1 | 12 |
| Thunder Dragon | 1000 | 170 | 45 | 310 | 1.5 | 350 | 1 | 13 |
| Hydra | 950 | 150 | 45 | 245 | 1.5 | 280 | 1 | 13 |
| Manticore | 1400 | 175 | 110 | 225 | 1.3 | 85 | 1 | 11 |
| Venom Basilisk | 1050 | 120 | 60 | 270 | 1.6 | 300 | 1 | 15 |
| Abyssal Serpent | 850 | 160 | 35 | 290 | 1.8 | 260 | 1 | 15 |

### Mythical Skill Database

Nâng cấp AA, Passive và Q/E/F theo danh sách sau. Ultimate R chỉ mở khóa tại Level 40.

**Magma**

- Phoenix: Magma Feather / Eternal Flame / Magma Orb / Eruption / Flame Wings / Phoenix Rebirth.
- Fire Kirin: Inferno Strike / Blazing Hunt / Flame Rush / Infernal Roar / Wildfire Storm / Infernal Charge.
- Magma Salamander: Molten Shot / Magma Shell / Lava Burst / Volcanic Armor / Heatquake / Volcanic Awakening.
- Inferno Dragon: Dragon Flame / Eternal Scorch / Inferno Breath / Lava Lake / Scorching Mark / Dragon's Inferno.

Ultimate của Phoenix kết hợp hiệu ứng lửa diện rộng và tự hồi phục. Những pet Magma khác tập trung vào sát thương diện rộng, Burn cường hóa và vùng dung nham.

**Glacial**

- Frost Dragon: Glacial Shard / Permafrost / Frozen Breath / Ice Prison / Arctic Domain / Absolute Zero.
- Ice Kirin: Frost Bolt / Eternal Trail / Glacial Dash / Crystal Storm / Frost Mirage / Eternal Winter.
- Frost Sabertooth: Glacial Claw / Frozen Hide / Frost Leap / Glacier Guard / Avalanche / Glacial Roar.
- Frost Wyrm: Frozen Orb / Ice Mastery / Ice Surge / Frozen Ring / Snow Cyclone / Blizzard Realm.

Absolute Zero có khả năng đóng băng quái thông thường trong vùng tác dụng tối đa 3 giây. Những pet Glacial khác tập trung vào Slow, Freeze, Shield và khống chế khu vực.

**Tidal**

- Leviathan: Tidal Shot / Ocean Heart / Tidal Orb / Greater Healing Wave / Abyssal Shield / Ocean's Blessing.
- Water Dragon: Dragon Current / River Blessing / Water Beam / Ocean Barrier / Sacred Pond / Great Flood.
- Abyssal Nereid: Aqua Cannon / Ocean Guardian / Whirlpool / Abyssal Dome / Sacred Current / Abyssal Sanctuary.
- Hippocampus: Ocean Dart / Swift Current / Ocean Jet / Healing Surge / Tidal Crash / Ocean Surge.

Ultimate Tidal kết hợp hồi máu, bảo vệ Player, sóng nước và hiệu ứng đẩy lùi hoặc hất tung quái.

**Quake**

- Behemoth: Giant Boulder / Ancient Armor / Mountain Throw / Titan Armor / Earth Shatter / World Breaker.
- Ancient Golem: Stone Fist / Unbreakable / Boulder Roll / Iron Fortress / Great Wall / Mountain Fortress.
- Earth Kirin: Seismic Horn / Tremor Rush / Mountain Charge / Tectonic Stomp / Earth Crusher / Continental Quake.
- Earth Basilisk: Crystal Shot / Mining Lord / Underground Rift / Crystal Pillar / Mineral Pulse / Tectonic Rupture.

Ultimate Quake tập trung vào chấn động diện rộng, giáp, khống chế và hỗ trợ khai thác đá. Mining Lord tăng hiệu suất farm đá 50%.

**Thunder**

- Raiju: Thunder Claw / Divine Speed / Lightning Flash / Thunder Chain / Supercharge / Thunder God.
- Thunder Kirin: Golden Spark / Storm Runner / Divine Step / Golden Horn / Divine Aura / Divine Thunder.
- Thunderbird: Storm Feather / Sky Predator / Thunder Dive / Golden Strike / Storm Domain / Sky Judgment.
- Thunder Dragon: Golden Lightning / Storm Charge / Thunder Sphere / Divine Beam / Lightning Prison / Heaven's Wrath.

Thunder God cường hóa Raiju trong 8 giây. Các Ultimate còn lại tập trung vào sấm sét vàng, sát thương tức thời và khống chế.

**Blight**

- Hydra: Triple Venom / Decay / Hydra Orb / Blight Lake / Decay Curse / Hydra's Wrath.
- Manticore: Blight Sting / Cursed Armor / Manticore Strike / Abyssal Armor / Venom Storm / Manticore's Curse.
- Venom Basilisk: Blight Bubble / Corrupted Trail / Blight Leap / Toxic Deluge / Silence Domain / Blight Kingdom.
- Abyssal Serpent: Abyssal Bolt / Cursed Hunter / Abyssal Web / Blight Cloud / Cursed Trap / Abyssal Plague.

Ultimate Blight tập trung vào Damage over Time, Decay, Silence, giảm DEF và giảm hồi phục của quái.

Mỗi kỹ năng cần có logic hoạt động thực sự. Không chỉ thay đổi tên, màu sắc hoặc sprite trong khi toàn bộ kỹ năng có cùng một chức năng.

Các thông số sát thương kỹ năng, bán kính, phạm vi, thời gian tác dụng và cooldown riêng có thể tự đề xuất hợp lý, nhưng phải đưa vào JSON để dễ cân bằng sau này.

---

## 14. Pet Stat Scaling

Tăng trưởng chỉ số pet từ Level 1 đến Level 40 bằng nội suy tuyến tính:

t = (PetLevel - 1) / 39.0

Stat = BaseStat + (MythicalStat - BaseStat) × t

Từ Level 40 đến Level 50:

- HP tăng thêm tối đa 25%.
- ATK tăng thêm tối đa 25%.
- DEF tăng thêm tối đa 25%.
- Movement Speed giữ nguyên.
- Attack Speed giữ nguyên.
- Attack Range giữ nguyên.

Awakened tại Level 20 thay đổi ngoại hình và cường hóa hiệu ứng kỹ năng.

Không để quá trình tăng level làm mất HP hiện tại một cách bất hợp lý. Điều chỉnh Current HP theo tỷ lệ Maximum HP khi tăng cấp.

---

## 15. Pet AI

Sử dụng Finite State Machine.

Các trạng thái:

- Idle.
- Follow.
- MoveToPosition.
- AttackTarget.
- Casting.
- Return.
- KnockedOut.

Hành vi mặc định là Follow Player.

Khi click chuột phải vào mặt đất:

- Pet dừng Follow.
- Di chuyển đến world position được chọn.
- Hiển thị một destination marker nhỏ.
- Dừng lại khi đến nơi.

Khi click chuột phải vào quái:

- Pet xác định mục tiêu.
- Di chuyển vào phạm vi đánh thường.
- Tự động đánh thường theo Attack Speed.
- Tiếp tục theo dõi mục tiêu đang di chuyển.
- Dừng khi mục tiêu không còn tồn tại hoặc vượt giới hạn hoạt động.

Khi nhấn Space:

- Hủy lệnh hiện tại.
- Pet quay lại Player.
- Trở về trạng thái Follow.

Pet cần tránh cây, đá và các vật cản. Có thể sử dụng steering behavior đơn giản trước, sau đó bổ sung A* pathfinding nếu cần.

Pet không được mắc kẹt vô hạn tại vật cản.

---

## 16. Skill System

Hệ thống kỹ năng lấy cảm hứng từ League of Legends.

- Passive: tự động hoạt động.
- Q: mở khóa tại Level 1.
- E: mở khóa tại Level 5.
- F: mở khóa tại Level 10.
- R: mở khóa tại Level 40.

Cooldown tham khảo:

| Skill | Cooldown |
|---|---|
| Q | 4–6 seconds |
| E | 8–12 seconds |
| F | 12–18 seconds |
| R | 60–90 seconds |

Hỗ trợ các loại kỹ năng:

- Linear Skillshot.
- Projectile.
- Cone Skillshot.
- Area of Effect.
- Targeted Ability.
- Self Buff.
- Player Buff.
- Dash.
- Healing.
- Shield.
- Persistent Ground Effect.

Hỗ trợ hai chế độ sử dụng kỹ năng:

**Quick Cast with Indicator:**

- Nhấn giữ phím để hiển thị phạm vi.
- Di chuyển chuột để căn kỹ năng.
- Thả phím để sử dụng.
- Có thể hủy thao tác ngắm kỹ năng.

**Instant Quick Cast:**

- Thi triển kỹ năng ngay khi nhấn phím.

Cho phép lựa chọn chế độ trong Settings.

Tất cả kỹ năng của pet phải tính phạm vi từ vị trí pet thay vì vị trí Player.

Hiển thị cooldown countdown trên icon kỹ năng.

Kỹ năng chưa mở khóa hoặc chưa hồi chiêu phải có trạng thái trực quan riêng.

---

## 17. Combat and Status Effect System

Xây dựng hệ thống combat dành cho game giả tưởng với:

- Damage calculation.
- Health management.
- Hit detection.
- Projectile system.
- Attack cooldown.
- Skill cooldown.
- Damage numbers.
- Shield system.
- Healing system.
- Status effect duration.
- Enemy target validation.

Status Effects:

| Effect | Gameplay Function |
|---|---|
| Burn | Damage over Time |
| Inferno | Enhanced Burn |
| Chill | Movement Speed Reduction |
| Freeze | Temporary Immobilization |
| Shock | Short Stun |
| Root | Movement Restriction |
| Silence | Disable Enemy Skills |
| Poison | Damage over Time |
| Decay | Reduced Healing and Defense |
| Regeneration | HP Recovery over Time |
| Fortify | Increased Defense |
| Shield | Absorb Damage |
| Knockback | Displace Enemy |
| Haste | Increased Movement Speed |
| Overcharge | Increased Attack Speed |

Thông số khởi đầu:

- Burn duration: 3 seconds.
- Chill: 25% movement speed reduction.
- Shock: 0.5 seconds.
- Freeze: tối đa 3 seconds đối với quái thông thường.
- Boss giảm 70% thời gian chịu hard crowd control.

Có giới hạn số stack cho các hiệu ứng tích lũy.

Không cho phép các hiệu ứng vô hạn hoặc chỉ số âm ngoài dự kiến.

Có thể sử dụng công thức giáp thử nghiệm:

FinalDamage = RawDamage × 100 / (100 + Defense)

Tất cả thông số cân bằng cần dễ chỉnh sửa.

---

## 18. Resource System

Các tài nguyên chính:

- Wood.
- Stone.
- Gold.
- Elemental Shard.
- Boss Core.

Wood thu thập từ cây hoặc khúc gỗ.

Stone thu thập từ các mỏ đá thông thường.

Gold kiếm được thông qua khai thác tài nguyên, đánh quái và đánh boss.

Elemental Shard rơi từ quái.

Boss Core rơi từ boss.

Resource nodes có:

- Position.
- Resource Type.
- Current Durability.
- Maximum Durability.
- Gathering Reward.
- Respawn Timer.
- Sprite.
- Collision Radius.

Resource node có thể rung nhẹ, phát particle hoặc thay đổi hình ảnh khi được khai thác.

Khi resource node hết tài nguyên, node biến mất và hồi sinh sau một khoảng thời gian.

---

## 19. Pet Shop

Pet Shop nằm trong Pause Menu khi nhấn ESC.

Các mục chính:

- Resume Game.
- Pet Collection.
- Pet Shop.
- Crafting.
- Settings.
- Save & Exit.

Pet Shop có sáu tab nguyên tố.

Mỗi pet card hiển thị:

- Pet Portrait.
- Pet Name.
- Element.
- Role.
- Price.
- Base Statistics.
- Basic Attack.
- Passive.
- Q/E/F Skills.
- Mythical Evolution.
- Ultimate Preview.
- Owned / Locked / Available status.

Pet thứ nhất của nguyên tố khởi đầu miễn phí.

Giá ba pet bổ sung của mỗi hệ lần lượt là:

- 3500 Gold.
- 5000 Gold.
- 7000 Gold.

Không được mua pet trùng lặp.

Pet đắt tiền hơn không nhất thiết mạnh hơn. Mỗi pet có vai trò, ưu điểm và hạn chế riêng.

---

## 20. Elemental Nexus

Tạo một vật phẩm Mythical có tên **Elemental Nexus**.

Description:

"A mythical crystal containing the essence of all six elements. Use it to unlock a new elemental bond."

Công thức chế tạo:

- 2000 Wood.
- 1500 Stone.
- 50 Elemental Shards.
- 3 Boss Cores.
- 5000 Gold.

Khi sử dụng Elemental Nexus:

- Hiển thị màn hình lựa chọn một nguyên tố chưa mở khóa.
- Mở khóa hệ nguyên tố đó vĩnh viễn.
- Nhận Starter Pet của hệ mới tại Level 1.
- Cho phép mua ba pet còn lại của hệ đó tại Pet Shop.
- Tiêu hao một Elemental Nexus.
- Không làm mất pet cũ.

Không tiêu hao vật phẩm khi người chơi hủy lựa chọn hoặc thao tác thất bại.

---

## 21. Pet Collection and Pet Switching

Pet Collection chứa tất cả pet người chơi đã sở hữu.

Mỗi pet có dữ liệu riêng:

- Level.
- EXP.
- HP.
- Evolution Stage.
- Skill Cooldowns.
- Ownership.
- Statistics.

Người chơi có thể chuyển đổi giữa các pet đã sở hữu, kể cả trong giao tranh.

Quy tắc:

- Chỉ một pet hoạt động tại một thời điểm.
- Pet cũ phải được thu hồi trước khi pet mới xuất hiện.
- Pet Switch Cooldown: 15 seconds.
- Không reset HP khi đổi pet.
- Không reset cooldown kỹ năng khi đổi pet.
- Không cộng dồn nội tại của nhiều pet.
- Pet không hoạt động không nhận EXP chiến đấu.
- Pet đã mua hoặc mở khóa không bị mất khi Player chết.
- Pet đang KnockedOut không thể được sử dụng cho đến khi hồi phục.

Hiển thị Pet Switch Cooldown trong giao diện Pet Collection.

---

## 22. Enemy System

Quái vật xuất hiện tự nhiên trên bản đồ.

| Enemy | Level Range | HP | Damage | EXP |
|---|---|---|---|---|
| Green Slime | 1–5 | 50 | 5 | 25 |
| Wild Boar | 5–10 | 150 | 12 | 80 |
| Wild Wolf | 10–20 | 300 | 25 | 180 |
| Stone Golem | 20–30 | 600 | 40 | 400 |
| Shadow Beast | 30–40 | 1000 | 65 | 800 |
| Elemental Drake | 40–50 | 2000 | 100 | 1500 |

Quái có các trạng thái AI:

- Idle.
- Wander.
- Chase.
- Attack.
- ReturnToSpawn.
- Defeated.

Quái phát hiện Player hoặc pet trong phạm vi nhất định.

Không sử dụng AI quá phức tạp trong phiên bản đầu tiên.

Mỗi loài quái cần có ngoại hình, tốc độ, attack animation và hành vi khác biệt.

---

## 23. Boss System

Có năm boss chính.

| Boss | Recommended Level | HP | Gold Reward |
|---|---|---|---|
| King Slime | 10 | 1500 | 500 |
| Alpha Wolf | 20 | 4000 | 1000 |
| Ancient Golem | 30 | 10000 | 2000 |
| Shadow Hydra | 40 | 25000 | 3500 |
| Elemental Overlord | 50 | 50000 | 5000 |

Boss có:

- Khu vực xuất hiện cố định.
- Boss Health Bar riêng.
- Ngoại hình lớn hơn quái thông thường.
- Bộ kỹ năng riêng.
- Attack animation.
- Skill indicators.
- EXP reward.
- Gold reward.
- Boss Core reward.
- Respawn timer.

Khi Player vào phạm vi boss, hiển thị tên và thanh HP của boss ở phía trên màn hình.

Không yêu cầu quest, NPC hoặc world event để triệu hồi boss.

Elemental Overlord là boss cuối game.

Sau khi đánh bại Elemental Overlord, hiển thị Victory Screen nhưng vẫn cho phép người chơi tiếp tục khám phá và phát triển pet.

---

## 24. Death and Respawn

Khi Player hết HP:

- Hiển thị Death Screen.
- Dừng gameplay phù hợp với trạng thái game.
- Cho phép chọn Respawn hoặc Return to Main Menu.

Khi Respawn:

- Player trở về khu vực khởi đầu.
- Player Level reset về 1.
- Player EXP reset.
- Mất Sword, Axe và Pickaxe.
- Mất Wood và Stone đang mang.
- Bắt đầu lại bằng tay không.

Dữ liệu giữ lại:

- Gold.
- Tất cả pet đã sở hữu.
- Pet Level.
- Pet EXP.
- Pet Evolution Stage.
- Kỹ năng pet đã mở khóa.
- Các nguyên tố đã mở khóa.

Đề xuất giữ lại Elemental Shards, Boss Cores và Elemental Nexus để không làm mất quá nhiều tiến độ sưu tầm pet.

Pet vẫn có thể hỗ trợ Player trong lượt chơi mới.

Không xóa toàn bộ save file khi Player chết.

---

## 25. User Interface and UX

Thiết kế UI lấy cảm hứng từ game fantasy hiện đại, kết hợp bố cục dễ nhìn của game .io và MOBA.

### Main Menu

Hiển thị:

- ELEMORA Logo.
- Tagline: Explore. Survive. Evolve.
- New Game.
- Continue.
- Settings.
- Exit Game.

Background có thể sử dụng môi trường rừng 2D với hiệu ứng chuyển động nhẹ.

### Starter Pet Selection

Hiển thị sáu nguyên tố với:

- Pet preview.
- Pet name.
- Element name.
- Role.
- Statistics.
- Skill descriptions.
- Select Pet button.

### Gameplay HUD

Góc trên bên trái:

- Player Portrait.
- Player Name.
- Player Level.
- Player HP Bar.
- Pet Portrait.
- Pet Name.
- Pet Level.
- Pet HP Bar.

Góc trên bên phải:

- Wood.
- Stone.
- Gold.
- Elemental Shards.
- Boss Cores.
- Mini Map nếu đã triển khai.

Phía dưới màn hình:

- EXP Bar.
- Equipment Hotbar.
- Q/E/F/R Skill Bar.
- Cooldown countdown.
- Passive icon.
- Pet Switch indicator.

Phía trên chính giữa:

- Boss Name.
- Boss Health Bar khi giao tranh với boss.

### UI Style

- Rounded panels.
- Dark translucent background.
- Gold accents.
- Element-specific colors.
- Clear typography.
- Smooth hover effects.
- Button animations.
- Tooltips.
- Responsive layout.
- UI scaling.

UI phải có cảm giác được thiết kế hoàn chỉnh, không giống giao diện debug hoặc bài tập lập trình đơn giản.

---

## 26. Animation and Visual Effects

Triển khai các hiệu ứng:

- Idle animation.
- Player movement.
- Pet movement.
- Tool swing animation.
- Attack animation.
- Hit flash.
- Damage numbers.
- Resource particles.
- Projectile trails.
- Level Up effect.
- Pet Evolution effect.
- Shield effects.
- Skill area indicators.
- Screen shake nhẹ khi boss hoặc Ultimate hoạt động.

Hiệu ứng nguyên tố riêng:

- Fire: flame particles, orange glow.
- Ice: snow particles, ice crystals.
- Water: bubbles, blue waves.
- Earth: dust, rock particles.
- Lightning: yellow electric arcs.
- Poison: purple and green magical clouds.
- Magma: molten ground effects.
- Glacial: frost particles, large ice fields.
- Tidal: waves and water rings.
- Quake: ground cracks and shockwaves.
- Thunder: golden lightning effects.
- Blight: dark purple magical mist.

Sử dụng particle pooling nếu cần để hạn chế cấp phát bộ nhớ liên tục.

Không lạm dụng hiệu ứng khiến gameplay khó quan sát.

Cung cấp tùy chọn giảm screen shake, particle density và hiệu ứng nhấp nháy trong Settings.

---

## 27. Audio System

Sử dụng hệ thống âm thanh của raylib.

Các nhóm âm thanh:

- Background Music.
- Ambient Forest Sounds.
- UI Click.
- Footsteps.
- Gathering Sounds.
- Combat Sounds.
- Skill Sounds.
- Boss Sounds.
- Level Up Sound.
- Evolution Sound.

Settings hỗ trợ:

- Master Volume.
- Music Volume.
- SFX Volume.
- Mute.

Nếu chưa có file âm thanh hợp lệ, game vẫn phải hoạt động bình thường.

Không sử dụng nhạc hoặc âm thanh có bản quyền khi chưa có giấy phép.

---

## 28. Save System

Sử dụng JSON để lưu game.

Dữ liệu cần lưu:

- Player name.
- Player position.
- Player level.
- Player EXP.
- Player HP.
- Equipment ownership.
- Resources.
- Gold.
- Owned pets.
- Individual pet progression.
- Active pet ID.
- Unlocked elements.
- Elemental Nexus count.
- Boss progression.
- Settings.
- Save version.

Hỗ trợ:

- New Game.
- Continue.
- Manual Save.
- Auto Save định kỳ.
- Save & Exit.
- Kiểm tra file save bị lỗi.
- Backup save.
- Không ghi đè save cũ nếu thao tác lưu thất bại.

Dữ liệu save và dữ liệu cấu hình gameplay phải được tách riêng.

---

## 29. Project Architecture

Không viết toàn bộ game trong main.cpp.

Sử dụng modular architecture và data-driven design.

Cấu trúc đề xuất:

```text
ELEMORA/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── .gitignore
├── assets/
│   ├── player/
│   ├── pets/
│   │   ├── basic/
│   │   ├── awakened/
│   │   └── mythical/
│   ├── enemies/
│   ├── bosses/
│   ├── equipment/
│   ├── environment/
│   ├── effects/
│   ├── icons/
│   ├── fonts/
│   └── audio/
├── data/
│   ├── pets.json
│   ├── skills.json
│   ├── evolutions.json
│   ├── enemies.json
│   ├── bosses.json
│   ├── equipment.json
│   └── balance.json
├── include/
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── Game.cpp
│   │   ├── InputManager.cpp
│   │   ├── AssetManager.cpp
│   │   └── GameStateManager.cpp
│   ├── entities/
│   │   ├── Player.cpp
│   │   ├── Pet.cpp
│   │   ├── Enemy.cpp
│   │   └── Boss.cpp
│   ├── systems/
│   │   ├── CombatSystem.cpp
│   │   ├── SkillSystem.cpp
│   │   ├── StatusEffectSystem.cpp
│   │   ├── EquipmentSystem.cpp
│   │   ├── ResourceSystem.cpp
│   │   ├── EvolutionSystem.cpp
│   │   ├── PetCollection.cpp
│   │   ├── ParticleSystem.cpp
│   │   ├── AudioSystem.cpp
│   │   └── SaveSystem.cpp
│   ├── world/
│   │   ├── World.cpp
│   │   ├── CameraController.cpp
│   │   └── CollisionSystem.cpp
│   └── ui/
│       ├── HUD.cpp
│       ├── MainMenu.cpp
│       ├── PauseMenu.cpp
│       ├── PetShop.cpp
│       ├── PetSelection.cpp
│       ├── PetCollectionUI.cpp
│       ├── CraftingMenu.cpp
│       └── SettingsMenu.cpp
├── tests/
└── saves/
```

Có thể điều chỉnh cấu trúc này nếu cần, nhưng phải giữ sự phân chia trách nhiệm rõ ràng.

Không tạo 24 class riêng biệt cho 24 pet.

Sử dụng:

- Pet.
- PetData.
- SkillData.
- EvolutionData.
- StatusEffect.
- Projectile.
- DamageEvent.
- ResourceNode.

Pet khác nhau chủ yếu thông qua dữ liệu JSON và các skill behavior có thể tái sử dụng.

Tách gameplay logic khỏi rendering để thuận tiện mở rộng multiplayer trong tương lai.

Sử dụng RAII để quản lý tài nguyên và đảm bảo texture, font, shader, âm thanh được giải phóng đúng cách.

---

## 30. Development Roadmap

Không cố gắng triển khai toàn bộ game trong một lần sinh code.

Hãy phát triển theo từng phase, đảm bảo game compile và chạy được sau mỗi phase.

### Phase 1 — Core Engine

- Thiết lập CMake và raylib.
- Game Window.
- Game Loop.
- Player Movement.
- Mouse Aiming.
- Camera System.
- Green Forest.
- Collision System.
- Asset Manager.
- Main Menu.

### Phase 2 — Resources and Equipment

- Wood and Stone.
- Gathering.
- Resource Respawn.
- Wooden Tool Crafting.
- Equipment Hotbar.
- Player EXP.
- Player Level.
- Equipment Tier Upgrades.

### Phase 3 — Starter Pet System

- Starter Pet Selection.
- Sáu Starter Pets.
- Follow AI.
- Right-click Movement.
- Right-click Target Selection.
- Basic Attacks.
- Passive Abilities.
- Q/E/F Skills.
- Skill Indicators.
- Status Effects.

### Phase 4 — Combat and Bosses

- Enemy AI.
- Enemy Spawning.
- Health System.
- Combat System.
- Projectiles.
- Damage Numbers.
- Enemy Rewards.
- Five Bosses.
- Boss Health Bar.

### Phase 5 — Evolution

- Pet EXP.
- Pet Level Scaling.
- Awakened Evolution.
- Mythical Evolution.
- Six starter Mythical Pets.
- Mythical Skills.
- Ultimate R.
- Evolution Animation.

### Phase 6 — Extended Pet Collection

- 18 pet cơ bản bổ sung.
- 18 dạng thần thoại bổ sung.
- Pet Shop.
- Pet Collection.
- Elemental Nexus.
- Pet Switching.
- Individual Pet Progression.

### Phase 7 — World Expansion

- Các biome còn lại.
- Enemy distribution.
- Boss territories.
- Environment sprites.
- Map UI.
- Performance optimization.

### Phase 8 — Final Polish

- Death and Respawn.
- Save and Load.
- Audio.
- Animations.
- Particle Effects.
- UI Polish.
- Settings.
- Fullscreen and Resize.
- Gameplay balancing.
- Bug fixing.
- Testing.

---

## 31. Yêu cầu làm việc với Codex

Trước khi viết code:

1. Kiểm tra các file và cấu trúc hiện tại của repository.
2. Kiểm tra compiler, CMake và raylib hiện có.
3. Không ghi đè hoặc xóa code đang hoạt động nếu không cần thiết.
4. Tạo kế hoạch triển khai theo roadmap.
5. Tạo GAME_DESIGN.md chứa các thông số gameplay quan trọng.
6. Tạo DEVELOPMENT.md để theo dõi phase đang thực hiện.

Trong quá trình triển khai:

- Chủ động tạo các file cần thiết.
- Viết code C++ hoàn chỉnh, có khả năng compile.
- Không chỉ viết pseudocode.
- Không để TODO thay thế những tính năng cốt lõi của phase hiện tại.
- Kiểm tra compiler errors.
- Kiểm tra runtime errors nếu môi trường cho phép.
- Fix warning quan trọng.
- Kiểm tra null pointers và invalid entity IDs.
- Không hardcode đường dẫn tuyệt đối trên máy cá nhân.
- Không sử dụng API không tồn tại trong raylib.
- Không tải thư viện hoặc tài nguyên không cần thiết.
- Không thay đổi gameplay đã thống nhất mà không ghi rõ lý do.
- Khi thiếu thông số cân bằng, sử dụng giá trị thử nghiệm hợp lý và lưu trong balance.json.
- Không giả vờ rằng game đã được chạy thử nếu môi trường không hỗ trợ chạy giao diện.
- Cập nhật README.md với hướng dẫn build và run trên Windows.

Ưu tiên chất lượng code, khả năng bảo trì, hiệu năng, trải nghiệm người chơi và tính mở rộng.

Sau mỗi phase:

- Build project.
- Thực hiện các bài kiểm tra phù hợp.
- Sửa lỗi phát hiện được.
- Tóm tắt tính năng đã triển khai.
- Liệt kê các file đã tạo hoặc chỉnh sửa.
- Cập nhật DEVELOPMENT.md.
- Ghi rõ tính năng nào chưa được kiểm tra.
- Không chuyển sang phase tiếp theo nếu phase hiện tại vẫn còn lỗi nghiêm trọng.

## 32. Bắt đầu thực hiện

Hãy bắt đầu bằng việc kiểm tra repository và môi trường phát triển hiện tại.

Sau đó triển khai **Phase 1 — Core Engine**.

Mục tiêu đầu tiên là tạo được một bản prototype ELEMORA chạy thực tế với:

- Main Menu đẹp.
- Một thế giới rừng 2D phong cách cartoon vector.
- Player có thể điều khiển bằng WASD.
- Player xoay theo chuột.
- Camera di chuyển mượt.
- Cây cối và đá được render rõ ràng.
- Collision hoạt động.
- HUD cơ bản.
- FPS ổn định.
- Project có cấu trúc modular.

Sau khi Phase 1 hoàn thành, tiếp tục phát triển các phase còn lại theo Master Prompt này.

Không được làm mất các tính năng đã hoạt động khi triển khai tính năng mới.

Hãy xây dựng ELEMORA như một dự án game indie thực sự, thay vì một chương trình demo đơn giản.



---

<!-- Design Update 1 — bổ sung chính thức ngày 2026-11-26. Nội dung bên dưới là NGUYÊN VĂN do chủ dự án cung cấp.
     Phần này bổ sung cho §1–32. Ở các điểm trùng lặp, Design Update 1 có hiệu lực (xem Phụ lục A.5). -->

# GAME DESIGN UPDATE — ELYMON

Hãy đọc GAME_DESIGN.md, DEVELOPMENT.md và Master Prompt hiện tại của dự án ELYMON.

Tôi muốn bổ sung các cơ chế gameplay dưới đây vào thiết kế chính thức của game.

Giữ nguyên toàn bộ tính năng đã thống nhất trước đó. Không thay đổi framework C++17 và raylib. Toàn bộ ngôn ngữ hiển thị trong game vẫn phải bằng tiếng Anh.

## 1. Food System — Apple

Bổ sung vật phẩm Apple.

- Player có 20% cơ hội nhận Apple sau mỗi lần khai thác cây thành công.
- Apple tự động được đưa vào Hotbar.
- Không cần đi nhặt.
- Một Apple hồi 15 HP cho Player hoặc Pet tùy đối tượng sử dụng.
- Không hồi máu vượt quá Maximum HP.
- Apple có stack tối đa 999.
- Phím 5 dùng để chọn Apple.
- Khi chọn Apple và click chuột trái, Player tiêu thụ một Apple để hồi 15 HP.
- Cooldown sử dụng Apple của Player là 1 giây.
- Mất Apple đang sở hữu khi Player chết.

## 2. Starter Support Tool — Apple Crossbow

Bổ sung một công cụ hỗ trợ có tên Apple Crossbow.

- Player được sở hữu miễn phí khi bắt đầu New Game.
- Được cấp lại miễn phí sau khi Player hồi sinh.
- Phím 6 dùng để chọn Apple Crossbow.
- Công cụ dùng Apple trong Hotbar làm vật phẩm tiêu hao.
- Chỉ dùng để cho pet trong game ăn táo.
- Không gây sát thương.
- Mỗi lần cho ăn thành công, Pet được hồi 15 HP và nhận 25 EXP.
- Pet vẫn nhận EXP khi đang đầy HP.
- Cooldown sử dụng là 1,5 giây.
- Mỗi lần sử dụng hợp lệ tiêu hao một Apple.
- Không tiêu hao Apple nếu không có pet hợp lệ để nhận.
- Không nâng cấp Apple Crossbow theo Equipment Tier.

Thêm sprite, animation và hiệu ứng hồi phục cho công cụ này.

## 3. Pet Experience System

Pet có Level và EXP riêng, tối đa Level 50.

Pet nhận EXP từ ba nguồn chính:

- Trực tiếp đánh bại quái: nhận 100% EXP Reward của quái.
- Assist Player đánh bại quái: nhận 60% EXP Reward của quái.
- Được Player cho ăn bằng Apple Crossbow: nhận 25 EXP.

Assist được ghi nhận khi pet gây sát thương, khống chế quái hoặc hỗ trợ Player bằng hồi máu, buff hoặc lá chắn trong giao tranh liên quan.

Áp dụng các quy tắc tương tự cho boss.

Không cho phép nhận đồng thời Kill EXP và Assist EXP từ cùng một mục tiêu.

Pet không hoạt động hoặc không tham gia giao tranh không nhận Combat EXP.

Pet mới mua hoặc mở khóa luôn bắt đầu tại Level 1.

Hiển thị Pet EXP Bar trong HUD và Pet Information.

Hiển thị hiệu ứng Floating EXP Text, chẳng hạn:

- +180 EXP
- +108 ASSIST EXP
- +25 FEEDING EXP

## 4. Pet Death and Respawn

Khi Pet HP bằng 0:

- Pet chuyển sang trạng thái KnockedOut.
- Dừng toàn bộ hành động, đánh thường và sử dụng kỹ năng.
- Pet biến mất khỏi khu vực gameplay.
- Bắt đầu Respawn Timer 75 giây.
- Hiển thị thời gian hồi sinh còn lại trên Pet HUD.
- Pet không mất Level, EXP, Skill Points, Skill Ranks hoặc Evolution Stage.

Sau 75 giây:

- Pet đã sẵn sàng hoạt động trở lại.
- Hồi phục 100% HP.
- Nếu pet vẫn được chọn làm Active Pet, pet xuất hiện bên cạnh Player và trở về trạng thái Follow.
- Nếu Player đang sử dụng pet khác, pet vừa hồi phục tiếp tục nằm trong Pet Collection.

Mỗi pet có Respawn Timer riêng.

Player có thể chuyển sang pet khác đang còn sống trong thời gian pet hiện tại hồi sinh.

Không cho phép Pet Switching tạo ra hai pet hoạt động cùng lúc hoặc bỏ qua Respawn Timer.

## 5. Skill Point System

Bổ sung hệ thống cộng điểm kỹ năng lấy cảm hứng từ League of Legends.

Mỗi pet có:

- Available Skill Points.
- Q Rank.
- E Rank.
- F Rank.
- R Rank.

Maximum Skill Rank:

- Q: 5.
- E: 5.
- F: 5.
- R: 3.

Tổng cộng 18 điểm kỹ năng.

Pet nhận một Skill Point khi đạt các level:

1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 33, 36, 40, 45, 50.

Level Requirement cho từng Skill Rank:

- Q: 1, 10, 20, 30, 40.
- E: 5, 12, 22, 32, 42.
- F: 10, 15, 25, 35, 45.
- R: 40, 45, 50.

Kỹ năng Rank 0 chưa được học và không thể sử dụng.

Không tự động cộng điểm kỹ năng. Cho phép Player tự lựa chọn hướng nâng cấp pet.

Không cho phép cộng vượt Maximum Rank hoặc chưa đủ Level Requirement.

Skill Points và Skill Ranks được lưu riêng cho từng pet.

Khi pet tiến hóa thành Awakened hoặc Mythical, giữ nguyên Skill Ranks đã học và chuyển sang bộ kỹ năng tương ứng của dạng tiến hóa mới.

## 6. Skill Rank Scaling

Mỗi kỹ năng của toàn bộ 24 Basic Pets và 24 Mythical Pets phải có bảng thông số theo từng Rank.

Các thông số có thể bao gồm:

- Damage.
- Healing Amount.
- Shield Amount.
- Cooldown.
- Duration.
- Range.
- Area Radius.
- Buff Strength.
- Status Effect Strength.
- Attack Scaling.

Mỗi lần tăng Rank:

- Tăng hiệu quả chính của kỹ năng.
- Giảm Cooldown.
- Có thể tăng các hiệu ứng phụ nếu phù hợp với vai trò của kỹ năng.

Không tăng tất cả thuộc tính một cách máy móc.

Ví dụ Fireball:

Rank 1: 30 Damage, 5 Burn Damage/s, 6s Cooldown.

Rank 2: 40 Damage, 7 Burn Damage/s, 5.5s Cooldown.

Rank 3: 50 Damage, 9 Burn Damage/s, 5s Cooldown.

Rank 4: 60 Damage, 11 Burn Damage/s, 4.5s Cooldown.

Rank 5: 70 Damage, 13 Burn Damage/s, 4s Cooldown.

Các thông số trên chỉ là giá trị cân bằng ban đầu.

Hãy xây dựng bảng thông số hợp lý cho từng kỹ năng khác, phù hợp với đặc điểm riêng của mỗi pet.

Lưu toàn bộ Skill Rank Data trong skills.json hoặc data files phù hợp.

Không hardcode toàn bộ thông số trực tiếp trong source code.

Không cho phép nâng Rank reset cooldown hiện tại hoặc tạo thêm lần sử dụng kỹ năng miễn phí.

## 7. Skill Upgrade UI

Cập nhật Skill Bar Q/E/F/R.

Hiển thị:

- Skill Icon.
- Skill Name.
- Current Skill Rank.
- Maximum Skill Rank.
- Cooldown Countdown.
- Available Skill Points.
- Upgrade Button (+).
- Locked State.
- Unlearned State.

Khi có Skill Point và đủ điều kiện nâng cấp, hiển thị nút cộng điểm trên icon kỹ năng.

Hỗ trợ:

- Click nút + để nâng cấp.
- Ctrl + Q để nâng Q.
- Ctrl + E để nâng E.
- Ctrl + F để nâng F.
- Ctrl + R để nâng R.

Đảm bảo thao tác nâng cấp không đồng thời kích hoạt kỹ năng.

Skill Tooltip phải hiển thị thông số hiện tại và thông số ở Rank kế tiếp.

Ví dụ:

Fireball — Rank 2/5

Damage: 40 → 50

Burn Damage: 7 → 9 per second

Cooldown: 5.5s → 5s

Next Rank Requirement: Level 20

## 8. Save System Update

Bổ sung dữ liệu cần lưu:

- Apple Count.
- Individual Pet EXP.
- Individual Pet Skill Points.
- Individual Pet Skill Ranks.
- Individual Pet Respawn Timer.
- Individual Pet KnockedOut State.

Không làm mất dữ liệu pet cũ khi cập nhật phiên bản save.

Bổ sung save migration nếu cần.

## 9. Development Roadmap Update

Tích hợp các tính năng mới vào roadmap hiện tại:

Phase 2 — Resources & Equipment:
- Apple drop system.
- Apple consumption.
- Apple Hotbar.
- Apple Crossbow.

Phase 3 — Starter Pet System:
- Pet Feeding.
- Pet EXP System.
- Skill Point System.
- Skill Rank Scaling.
- Skill Upgrade UI.

Phase 4 — Combat & Bosses:
- Pet Kill EXP.
- Pet Assist EXP.
- Combat Contribution Tracking.
- Pet KnockedOut.
- Pet Respawn Timer.

Phase 5 — Mythical Evolution:
- Giữ Skill Ranks khi tiến hóa.
- Mythical Skill Scaling.
- Ultimate Rank 1–3.

Phase 6 — Extended Pet Collection:
- Mỗi pet có EXP, Skill Points, Skill Ranks và Respawn Timer độc lập.

Phase 8 — Final Polish:
- Save/Load toàn bộ dữ liệu mới.
- Cân bằng EXP, Damage, Healing, Shield và Cooldown.
- Kiểm tra UI và Gameplay.

Trước mắt, hãy cập nhật GAME_DESIGN.md và DEVELOPMENT.md với toàn bộ yêu cầu trên.

Nếu một tính năng thuộc Phase đã hoàn thành, hãy kiểm tra source code và lập kế hoạch bổ sung vào Phase tương ứng mà không làm hỏng tính năng đang hoạt động.

Không triển khai tất cả tính năng cùng lúc nếu chưa đến Phase tương ứng.

Giữ nguyên tên game ELYMON, sử dụng C++17 và raylib, toàn bộ giao diện game bằng tiếng Anh.

---
---

# PHỤ LỤC A — Ghi chú phân tích (không phải yêu cầu)

Phụ lục này ghi lại những điểm trong thiết kế cần chủ dự án xác nhận, hoặc cần một giá trị thử nghiệm. Nó không thay đổi bất kỳ yêu cầu nào ở trên. Khi một điểm được chốt, ghi quyết định vào **Design Change Log** bên dưới.

## A.1 Điểm cần xác nhận

| # | Vấn đề | Mục liên quan | Đề xuất xử lý tạm (chờ xác nhận) |
|---|---|---|---|
| 1 | ~~Tên game trong tài liệu là **ELEMORA**, nhưng thư mục và Project đặt là **Elymon/ELYMON**.~~ | §1, §32 | ✅ **Đã chốt (2026-11-26):** tên game là **ELYMON**. |
| 2 | **Ancient Golem** vừa là Mythical Pet (tiến hóa của Armadillo) vừa là Boss Level 30. | §13, §23 | Giữ nguyên cả hai tên; dùng ID nội bộ khác nhau (`pet_ancient_golem`, `boss_ancient_golem`). Cân nhắc đổi tên một trong hai. |
| 3 | Nguồn EXP của pet chưa được định nghĩa cụ thể (chỉ nói "pet nhận EXP riêng khi đang được sử dụng" và "nhận tiến độ tương ứng khi Player lên level"). | §6, §9, §21 | Pet hoạt động nhận một tỷ lệ EXP chiến đấu/khai thác của Player; tỷ lệ lưu trong `balance.json`. |
| 4 | Mốc mở khóa E (Lv 5), F (Lv 10), R (Lv 40) — chưa ghi rõ là level của **pet** hay **Player**. | §16 | Hiểu là level của pet (vì R gắn với tiến hóa Mythical của pet). |
| 5 | Cách pet hồi phục từ trạng thái **KnockedOut** chưa được định nghĩa. | §15, §21 | Hồi phục sau một khoảng thời gian (giá trị trong `balance.json`), hồi lại một phần HP. |
| 6 | Lượng Gold, tỷ lệ rơi Elemental Shard từ quái và lượng Gold khi khai thác chưa có số liệu. | §18, §22 | Đặt giá trị thử nghiệm trong `balance.json`. |
| 7 | Quái có "Level Range" nhưng không nói chỉ số có tăng theo level trong khoảng đó hay không. | §22 | Phiên bản đầu dùng chỉ số cố định theo bảng; hệ số scale (nếu có) để trong `enemies.json`. |
| 8 | Silence vô hiệu hóa kỹ năng quái, Decay giảm hồi máu quái — nhưng quái thường chưa có kỹ năng hay hồi máu. | §17, §22 | Hiệu ứng vẫn được triển khai đầy đủ; tác động thực tế chủ yếu lên Boss (có bộ kỹ năng riêng). |
| 9 | HUD và Save có **Player Name**, nhưng chưa có màn hình nhập tên. | §25, §28 | Thêm ô nhập tên ở bước New Game (trước Starter Pet Selection), có tên mặc định. |
| 10 | Phase 3 cần mục tiêu để thử click phải lên quái, đánh thường, kỹ năng và status effect, nhưng Enemy AI thuộc Phase 4. | §30 | Phase 3 dùng một loại quái/hình nộm luyện tập đơn giản (training dummy); AI thật làm ở Phase 4. |
| 11 | Mặc định 1920 × 1080 có thể lớn hơn màn hình laptop. | §2 | ✔ Đã triển khai ở Phase 1 theo đề xuất này (xem A.3). |
| 12 | Cooldown Pet Switch (15 s) và KnockedOut: khi pet đang hoạt động bị KnockedOut, Player có được đổi pet ngay không? | §21 | Cho phép đổi sang pet khác nếu Switch Cooldown đã hồi. |
| 13 | Khi Player chết, pet hoạt động hồi HP hay giữ HP hiện tại? | §21, §24 | Giữ quy tắc "không reset HP khi đổi pet"; khi Respawn, pet đang KnockedOut tiếp tục đếm thời gian hồi phục. |

## A.2 Ràng buộc kỹ thuật rút ra

- Ngôn ngữ C++17, raylib, CMake, Windows; không dùng SDL2, Unity, Unreal, Godot.
- JSON qua nlohmann/json; dữ liệu cấu hình (`data/`) tách biệt với save (`saves/`).
- Mọi chỉ số cân bằng nằm trong file JSON, không hardcode trong logic.
- Một class `Pet` dùng chung cho 24 pet; khác biệt đến từ dữ liệu và skill behavior tái sử dụng.
- Gameplay logic tách khỏi rendering; RAII cho texture, font, shader, âm thanh.
- Game phải chạy được khi thiếu asset hình và âm thanh (procedural / placeholder).
- Không ghi đè save cũ nếu lưu thất bại (ghi file tạm rồi đổi tên, có backup).

## A.3 Quyết định triển khai Phase 1

Những điểm dưới đây là cách hiểu cụ thể của yêu cầu khi viết code Phase 1. Chúng không thay đổi gameplay đã thống nhất; nếu chủ dự án muốn khác, chỉ cần sửa `data/balance.json` hoặc báo lại.

| Chủ đề | Cách triển khai | Lý do |
|---|---|---|
| Cây (§3, §5) | Chỉ **thân cây** có collision; tán lá vẽ phía trên Player và mờ dần khi Player đi vào dưới tán. | Giống cảm giác Taming.io trong ảnh tham chiếu; Player vẫn không đi xuyên được thân cây. |
| Bụi cỏ (§5) | Bụi cỏ nhỏ là trang trí, **không có collision**. Cây và đá có collision. | "Bụi cỏ" là vật trang trí mặt đất; tránh làm bản đồ quá chật khi di chuyển. |
| Chồng lấn (§5) | Cây, đá, bụi không chồng lên nhau (kiểm tra bằng bán kính hiển thị + khoảng đệm). Hoa, cỏ, lá rụng là decal mặt đất nên được phép nằm chồng. | Đúng yêu cầu "không để cây, đá... chồng lên nhau". |
| Biome (§5) | Ở Phase 1, toàn bộ bản đồ 6000 × 6000 là Green Forest. Các biome khác chia vùng ở Phase 7. | Roadmap: hoàn thiện Green Forest trước. |
| Cửa sổ (§2) | Mặc định 1920 × 1080; nếu màn hình không đủ chỗ thì tự thu nhỏ về khung 16:9 vừa màn hình. Fullscreen dạng borderless (F11 / Alt+Enter). | Phụ lục A #11. |
| Camera | Zoom theo chiều cao cửa sổ, nên lượng thế giới nhìn thấy không phụ thuộc độ phân giải (`camera.baseZoom`, `camera.referenceHeight`). | Gameplay công bằng ở mọi kích thước cửa sổ. |
| Font | Dùng `assets/fonts/ui.ttf` và `title.ttf` nếu có; nếu không thì dùng Segoe UI có sẵn trên Windows (tìm qua `%WINDIR%`, không hardcode đường dẫn). | Không phụ thuộc file chưa có bản quyền rõ ràng. |
| Settings (§25, §27) | Phase 1 có Display Mode, Show FPS, Interface Scale. Âm thanh, chế độ cast, hiệu ứng và việc lưu settings ra file làm ở Phase 8. | Roadmap Phase 8. |

## A.4 Quyết định triển khai Phase 2

Các giá trị dưới đây đều nằm trong `data/balance.json` hoặc `data/equipment.json` và có thể chỉnh mà không sửa code.

| Chủ đề | Cách triển khai | Lý do |
|---|---|---|
| Durability (§18) | Durability là **số lần khai thác thành công**. Mỗi lần trúng, Player nhận lượng tài nguyên bằng chỉ số Gathering của công cụ (§7). Cây 10 lần, khúc gỗ 4 lần, đá 12 lần. | Giữ đúng định nghĩa "Gathering là số tài nguyên thu được sau mỗi lần khai thác". |
| Công cụ khai thác | Gỗ: Axe theo bảng tier; tay không, Sword, Pickaxe được 1. Đá: **chỉ Pickaxe**. Tay không và Sword đánh vào đá thì không ra gì, và game hiện gợi ý cần Pickaxe. | §7 chỉ cho tay không Wood Gathering = 1. |
| Sát thương Axe/Pickaxe | Axe 8/12/18/26/40, Pickaxe 7/11/16/24/36 theo tier (giá trị thử nghiệm, dùng cho combat ở Phase 4). | §7 chỉ quy định sát thương của Sword và tay không. |
| EXP và Gold | Mỗi đơn vị Gỗ = 3 EXP, mỗi đơn vị Đá = 5 EXP. Gold nhận khi khai thác hết một node: cây 4, khúc gỗ 2, đá 6. | §6 và §18 không có số liệu; đây là giá trị thử nghiệm. |
| Tăng chỉ số mỗi level | Max HP +10, Attack +1, Defense +1 (Defense gốc 2). Khi Max HP tăng, HP hiện tại giữ nguyên tỷ lệ. | Giá trị thử nghiệm. Giữ tỷ lệ HP theo tinh thần §14. |
| Khúc gỗ (§7) | Thêm loại node "fallen log" trong rừng, có 5 khúc nằm sẵn quanh điểm spawn. | §7: "dùng tay không thu thập gỗ từ những khúc gỗ hoặc cây". Vùng spawn không có cây nên cần gỗ ở gần. |
| Hồi sinh (§18) | Cây bị chặt để lại gốc cây (không có collision), mọc lại sau 45 giây. Khúc gỗ hồi sau 30 giây, đá sau 60 giây. Node chỉ hồi sinh khi Player không đứng ở chỗ đó. | Tránh kẹt Player trong vật thể vừa hồi sinh. |
| Chế tạo | Công cụ vừa chế tạo được cầm lên tay ngay. Không chế tạo trùng được. Menu Crafting (phím C hoặc Pause Menu) tạm dừng game. | Thuận tiện cho người chơi; game chơi đơn nên tạm dừng là hợp lý. |
| Hotbar | Phím 1–4 hoặc click vào ô để chọn. Ô của công cụ chưa chế tạo bị khóa và hiện cách chế tạo khi rê chuột vào. | §8 và §25. |
| Âm thanh Level Up (§6) | Đã có hệ thống âm thanh cơ bản: tiếng vung, tiếng khai thác gỗ/đá, chế tạo, lên cấp, nâng tier và click UI. Âm thanh được tổng hợp bằng code; đặt file vào `assets/audio/` sẽ thay thế. Thanh chỉnh âm lượng và nhạc nền vẫn để Phase 8. | §6 yêu cầu có âm thanh Level Up ngay khi có hệ thống level. |
| Thống kê (TAB) | Giữ TAB để xem chỉ số Player. Phần chỉ số Pet sẽ thêm ở Phase 3. | §8. |
| Công cụ kiểm thử | Chỉ khi build với `-DELYMON_DEV_TOOLS=ON`: F6 cho +100 Gỗ/Đá, F7 +1 level, F8 +10 level. Bản build thường không có các phím này. | Giúp kiểm tra nhanh các tier mà không cần chơi đến Level 50. |

## A.5 Đối chiếu Design Update 1 với Master Prompt

| Điểm | Cách áp dụng |
|---|---|
| Nguồn EXP của pet (Phụ lục A #3) | Đã chốt theo Design Update §3: kill 100%, assist 60%, cho ăn 25 EXP. Dòng §6 "Pet đang hoạt động nhận tiến độ phát triển tương ứng" được hiểu là tiến độ đến từ ba nguồn này. Pet không nhận EXP khi Player khai thác tài nguyên. |
| Mở khóa Q/E/F/R (Phụ lục A #4) | Đã chốt: theo **level của pet**, qua hệ thống Skill Point (Design Update §5). Rank 1 của Q/E/F cần Level 1/5/10, khớp với §16. |
| KnockedOut (Phụ lục A #5) | Đã chốt: hồi sinh sau 75 giây, hồi 100% HP (Design Update §4). Phần kích hoạt trong giao tranh thuộc Phase 4. |
| Công thức EXP của pet | Design Update không nêu công thức, nên dùng chung dạng với Player: `round(100 × Level^1.5)`, tối đa Level 50, chỉnh trong `balance.json`. |
| Apple và "Hunger System" (§4) | Apple chỉ dùng để hồi máu và cho pet ăn, không có cơ chế đói. Không mâu thuẫn với việc §4 loại bỏ Hunger System. |
| Apple rơi từ "khai thác cây" | Chỉ áp dụng cho **cây đứng**, không áp dụng cho khúc gỗ. |
| Ăn Apple khi đầy máu | Không tiêu hao Apple và hiện thông báo, vì Apple không được hồi vượt Maximum HP. |
| Mục tiêu cho ăn hợp lệ | Pet đang hoạt động, còn sống và ở trong tầm của Apple Crossbow. Táo bay tự động về phía pet. |
| Tên trên hotbar | Ô 6 hiển thị nhãn "Feeder" như ảnh mẫu; tên đầy đủ "Apple Crossbow" hiện trong tooltip. |
| Mục tiêu thử nghiệm (Phụ lục A #10) | Có "Training Ground" gần điểm xuất phát: Training Dummy đứng yên, Moving Target chạy qua lại và một Sparring Dummy đánh nhẹ Player để thử hồi máu và lá chắn. HP của Player không xuống dưới 1 cho đến khi có hệ thống Death ở Phase 8. |
| Tên Player (Phụ lục A #9) | Có ô nhập tên ngay trên màn hình chọn Starter Pet, tên mặc định là "Explorer". |
| R ở Phase 3 | Dạng Basic không có Ultimate. Ô R hiển thị Locked ("Unlocks with Mythical evolution at Level 40"); Rank 1–3 thuộc Phase 5. |
| Skill Point đầu tiên | Pet mới ở Level 1 có 1 Skill Point nhưng Q chưa được học, vì Design Update §5 yêu cầu không tự cộng điểm. Màn hình hiện nút + và huy hiệu "+1 SP" để người chơi nhấn Ctrl+Q ngay. |
| Hai kiểu thi triển (§16) | Mặc định **Quick Cast with Indicator**: giữ phím hiện vùng tác dụng, thả phím để dùng; ESC hoặc chuột phải hủy. **Instant Quick Cast** bật trong Settings → Skill Casting. |
| Tầm Apple Crossbow | 650 đơn vị (chỉnh trong `balance.json` → `items.feederRange`). |
| Nhãn giai đoạn trên HUD | Basic / Awakened (Lv 20) / Mythical (Lv 40) chỉ hiển thị theo level; tiến hóa thật và Ultimate thuộc Phase 5. |

## Design Change Log

| Ngày | Thay đổi | Lý do | Người duyệt |
|---|---|---|---|
| 2026-11-30 | **4C-1 (chờ duyệt):** túi đồ 33 ô (hotbar 1–9 = ô 0–8), công cụ là vật phẩm (ô nhà phím 1–3, ô khoá gợi ý Q7), túi đồ rơi trên đất 10 phút khi đầy (Q6), Tab = Inventory không dừng thế giới (Statistics là một tab), Meat hồi 30 HP, Bow Lv 5 (40 Wood + 15 Stone; 10–22 + Attack Bonus, tầm 700, hồi 0,8 s) + Arrow (10 Wood + 2 Stone → 10), vật liệu thú Hide/Fang/Feather/Silk/Chitin/Shell/Ember. Số liệu thử, `docs/INVENTORY_DESIGN.md`. | Kế hoạch §6 đã duyệt (Q6, Q7, Q13) + chủ dự án "qua phần tiếp theo". | Chờ chủ dự án duyệt chất lượng/số liệu |
| 2026-11-30 | **Nhịp độ EXP nhanh hơn:** chặt cây/gỗ 6 EXP/đơn vị (cũ 3), đá 10 (cũ 5), cho pet ăn 40 EXP (cũ 25); hạ thú: player 200 % EXP loài, pet kill 250 %, assist 150 % (không nhận cả hai). **4B-2:** đủ 27 loài ở 6 biome; đòn xa Spit (than) và Web (làm chậm 45 % trong 2,5 s); elite vùng ngoài hiếm như gấu/hổ/sư tử. Số liệu là số thử. | Chủ dự án: "nhịp độ game hơi lâu", "qua phần tiếp theo". | Chủ dự án (số EXP cụ thể chờ duyệt) |
| 2026-11-30 | **Review 4B-1:** thú passive chỉ chạy khi bị tấn công; thêm thú lớn elite Bear, Tiger (Verdant), Lion (Golden Dunes), hiếm hơn lợn rừng và sói; EXP pet: kill 150 %, assist 90 % EXP của con thú (thay 100 % / 60 %); bản đồ diện tích ×2 (20 400², thay Q4 14 400²), mật độ prop/thú giữ nguyên. | Yêu cầu trực tiếp của chủ dự án; chọn "diện tích ×2" và "sư tử ở Dunes". Số liệu thú lớn là số thử. | Chủ dự án |
| 2026-11-29 | **4B-1 (chờ duyệt):** thú hoang theo tổ gắn vùng/biome (rời đi an toàn khi xoay biome); passive bỏ chạy, neutral đánh trả, aggressive săn theo bầy và không vào trại (900); player đánh thú bằng tay/công cụ (sát thương công cụ + Attack Bonus); mọi con đội hạ được cho player EXP + Gold của loài, pet kill 100% / assist 60% (gồm hồi máu/khiên/buff cho player trong 10 s); chết do thú → hình phạt Q3 một lần + Death Screen, hồi sinh ở trại với 5 s bảo vệ, pet giữ nguyên máu/trạng thái ngất. Bảng số thử `docs/WILDLIFE_DESIGN.md` §5. | Cách hiểu của agent khi triển khai 4B-1 (`docs/PHASE_4_PLAN.md` §17). | Chờ chủ dự án xác nhận |
| 2026-11-29 | **Biome Rotation R1–R8:** Azure Coast cố định với biển, 5 biome còn lại xoay giữa 5 vùng (mỗi lần đều đổi vùng); mọi chất lỏng chặn như nhau và không đổi khi xoay (băng không đi được); cây/đá chính mỗi biome cho Wood/Stone với số liệu node hiện có, táo chỉ từ cây Verdant; trại/Training Ground/landmark luôn được bảo vệ; giữ "Discovered" + thêm "Entering <biome>"; đồng hồ dừng khi World Map/Pause. Thay các điểm "băng đi được" và "scenery không khai thác được" của 4A-2. | Phân tích `docs/PHASE_4_PLAN.md` §15 | Chủ dự án ("Duyệt theo đề xuất") |
| 2026-11-29 | **Q3 Player Death** (thay §24): Player Lv 1, EXP 0, mất Inventory/Hotbar/trang bị, **Gold 0**; giữ pet + tiến trình pet, công trình, Chest + đồ trong Chest, world progress, rotation timer, settings; Death Screen (Respawn / Save & Return to Menu), phạt một lần. **Q8:** Save Foundation trong 4C, mỗi subphase mở rộng save. **Dynamic Biome Rotation:** vị trí 6 biome xáo mỗi 12 phút (cảnh báo 60 s, chuyển 5–8 s), luôn đủ 6 biome — thay câu "không đổi biome theo thời gian" của prompt Phase 4. Chi tiết `docs/PHASE_4_PLAN.md` §14–§15. | Prompt bổ sung của chủ dự án | Chủ dự án (thiết kế kỹ thuật rotation chờ chốt R1–R8) |
| 2026-11-29 | **4A-2 (chờ duyệt):** nước đóng băng ở Frozen Tundra đi được; scenery 5 biome ngoài chưa khai thác được tới 4C (Wood/Stone/Apple vẫn chỉ ở Verdant); World Map (M) tạm dừng game; sương mù khám phá đặt lại khi New Game cho tới khi có save (4H). | Cách hiểu của agent khi triển khai 4A-2, ghi trong `docs/PHASE_4_PLAN.md` §13. | Chờ chủ dự án xác nhận |
| 2026-11-29 | **Phase 4 mới** (World Expansion, Survival, Building & Pet Taming, 4A–4H) thay roadmap §30 Phase 4/6/7 và phần Save của Phase 8; mở Base Building và bán vật phẩm (§4 cũ loại trừ). 6 biome thay 7 vùng §5; bỏ quái/boss §22–23 cũ; Pet Shop 18 pet + Elemental Nexus hoãn. Bản đồ 14 400²; Tab = Inventory, ` + P = Pet Collection, G = tương tác; "Elemental Bond"; một instance mỗi loài; Pet Switch Cooldown 15 s, pet trong collection không tự hồi máu; nước sâu/dung nham chặn. Q3 (Player death) và Q8 (khung save) còn mở. Chi tiết `docs/PHASE_4_PLAN.md` §2, §10. | Prompt Phase 4 của chủ dự án; trả lời "Duyệt theo đề xuất". | Chủ dự án |
| 2026-11-28 | Revision sau review Owl: Glacial Bloom chuyển sang bung quanh chính cú, bán kính180/200/220; giữ damage/Freeze/sương/cooldown. Inferno chuyển từ nova quanh cáo sang projectile hướng thẳng khóa lúc tụ, tầm620/speed520/radius28; nổ170/190/210 khi chạm địch/vật cản hoặc hết tầm. Inferno trên địch và vùng đất7s; props trong vùng có lửa7s, không phá/hái tự động. Giữ damage80/120/160 +80%ATK, InfernoDPS10/14/18, groundDPS8/12/16, cooldown60/52/45. SFX Basic/Q/E Ice sửa mất tiếng, R/Freeze thiết kế lại theo tiếng băng vỡ mạnh. | Yêu cầu trực tiếp trong chat: R Owl quanh cú và rộng hơn; R Fox cầu lửa lớn bay tới địch, nổ/đốt khoảng7s, giao agent cân bằng phạm vi nổ. Thay hướng R cũ trong kế hoạch; các con số mới cần chơi thử để chốt balance. | Chủ dự án duyệt hướng/phạm vi công việc; Codex chọn số liệu thử nghiệm theo yêu cầu |
| 2026-11-28 | D5-A Snowy Owl: duyệt **Glacial Bloom** theo D1 §6.3. Tụ0.35s, chọn điểm tầm420; bán kính150/165/180; damage70/100/130 +60%ATK; Freeze1/1.2/1.4s, sau đó sương3s Slow40%; cooldown60/54/48s; Base học Lv10/25/40 bằng Skill Point. Không Mythical enhancement. | Chủ dự án trả lời "Duyệt Glacial Bloom với thông số trên" trong chat Codex. Bản triển khai vẫn chờ duyệt chất lượng VFX/SFX; ba R còn lại chưa duyệt. | Chủ dự án |
| 2026-11-26 | Tạo tài liệu v1.0 từ Master Prompt (nguyên văn). | Khởi tạo dự án. | Chủ dự án |
| 2026-11-26 | Tên game hiển thị đổi từ **ELEMORA** thành **ELYMON**. Phần nguyên văn §1–32 giữ nguyên; "ELEMORA" trong đó được hiểu là ELYMON. | Chủ dự án yêu cầu Main Menu mang tên ELYMON (Phụ lục A #1). | Chủ dự án |
| 2026-11-26 | Thêm Phụ lục A.3: quyết định triển khai Phase 1. | Ghi rõ cách hiểu yêu cầu khi code Phase 1. | Chờ chủ dự án xem |
| 2026-11-26 | Thêm Phụ lục A.4: quyết định triển khai Phase 2 (durability, công cụ khai thác, EXP/Gold, khúc gỗ, hồi sinh, âm thanh cơ bản). | Ghi rõ các thông số và cách hiểu yêu cầu chưa có số liệu. | Chờ chủ dự án xem |
| 2026-11-26 | **Design Update 1** (nguyên văn, trước Phụ lục A): Apple, Apple Crossbow, Pet EXP, Pet KnockedOut/Respawn, Skill Point, Skill Rank Scaling, Skill Upgrade UI, cập nhật Save và Roadmap. Thêm Phụ lục A.5. | Chủ dự án bổ sung thiết kế. | Chủ dự án |
| 2026-11-27 | Phụ lục A.5 thêm 4 quyết định triển khai Phase 3 (Skill Point đầu tiên, kiểu thi triển mặc định, tầm Apple Crossbow, nhãn giai đoạn). Không thay đổi yêu cầu. | Ghi rõ cách hiểu khi code Phase 3. | Chờ chủ dự án xem |
| 2026-11-27 | **Ultimate R của dạng Base** (thay cho §11–12 "R mở khóa khi tiến hóa Mythical"): mỗi pet Base có R riêng, học bằng Skill Point, rank 1/2/3 ở Lv 10/25/40, không cần Mythical; R tụ lực thật 0.35 s; Petrify là status riêng. Ultimate của dạng Mythical (§13) và phần cường hóa chờ Phase 5. Chi tiết: `docs/SKILL_VFX_SFX_PLAN.md` §0, §6. | Chủ dự án xác định cách hiểu cũ là sai (Phase 3.5H-D). | Chủ dự án |
