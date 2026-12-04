# Curated walker previews

`--sandbox-visuals <profile.json>` is an optional display layer for Clay, Pottery and Household couriers; schema 3 also permits FireInspector, schema 4 Supplier/Distributor schema 5 Service and schema 6 HealthWorker. The menu's **Walker JSON...** button selects the same kind of profile for the current app session. Store custom profiles referring to your legally obtained game data under ignored `.local/visuals/`. Built-in compatibility resources contain OpenEmperor metadata only; custom profiles and original frames are not bundled. F2 switches all configured roles between sprites and ordinary courier markers; the World, save schema, and rule profile do not change. An unconfigured role retains its marker.

Schema7 adds `music`, `acrobat`, `drama` and `venue_music` as visual roles8–11,
compact direction transforms and a static idle transform. The separately
fingerprinted complete built-in pack replaces the historical configuration
only after atomic preparation; the existing profiles below remain its fallback.
See the [OE62 source and role inventory](rendering/oe62-original-walker-animations.md).

## Rule36 Agriculture actors (AGRI-MAC12)

Only the latest explicitly selected Rule36 presentation uses MAC12's prepared
actor cache and recognizable authored geometry. Historical Rules1–35 keep their
existing sprites, markers, role assignments and visibility. Actual World
channels/lifetime IDs, interpolated positions, current edges, work counters and
sole typed cargo remain authoritative; no actor, gameplay rule or save schema
is added.

| Actual actor | Pixels / provenance | State selection |
| --- | --- | --- |
| Raw Food supplier/distributor couriers | Existing admitted Original clip pixels with their existing curated profession mapping | Existing profile clips remain unchanged and preferred; no loaded-family or native profession inference. |
| Physical Food Grower / Hemp Grower | `AUTHORED` person and tool/cargo geometry; no qualified Original animation role | Real assigned plot, lifetime, edge and Food tending/harvest counters. Hemp pickup is instantaneous and gets no invented tending loop. |
| Plantation Grower | `AUTHORED` person/cargo geometry | Actual paid source, assigned plant, monotone lifetime, pickup and return. Documented source-specific walking families are not newly admitted: all three together exceed the unchanged profile budget. |
| Mill/Shop meal couriers and Warehouse Food courier | `AUTHORED` cart/person/cargo geometry | Actual path, transfer sequence, return leg and picked-but-unsettled cargo; no stock or delivery inferred from a cart. |
| Boat49 / Hunter40 | `AUTHORED` hull/person, equipment and cargo geometry | Actual outward/pursuit, fishing/hunting work, return and unload phases; unloading is distinct from fishing/hunting. Original animation registrations remain unqualified. |
| Wild Pig75 / Pheasant76 / Antelope77 | Distinct `AUTHORED` animal geometry | Actual saved species, living ID, current/begun edge and direction. No decorative population, kill or birth is created by rendering. |

Four storage directions distinguish front/back as well as left/right. Authored
pose phases use current saved edge/work progress only, never ambient World-tick
or frame-time modulus. Paused/frozen counters retain the same pose; road-waiting
actors stand, while an already begun physical return remains movement. Food,
Hemp and plantation idle channels have no visible actor. Picked cargo stays
visible until its actual return. A fresh F5/F9 view derives the same pose without
previous-frame observations. These authored poses do not establish Original
cadence, action-bank, foot-anchor or animation parity.

`AgricultureActorPresentationCache` holds at most58 value descriptors. Meshes
are prepared outside drawing/hover, each bounded to128 triangles and requiring
zero source assets/textures. The existing atomic SHA-qualified, eagerly
deduplicated walker packs keep their64MiB,320-alias and256-physical-asset limits;
no incomplete source family or budget increase is used to make a role appear
qualified. Shared immutable mesh ownership preserves the submitted draw/hit
silhouette across intervening updates. Only authored triangle edges have the
one-display-pixel-per-axis SDL raster-rounding envelope; native sprite alpha
and historical hit behavior remain exact, without DPI/camera offsets.

The [building contract](building-visual-profile.md#rule36-agriculture-state-presentation-agri-mac12)
records fields, sources and infrastructure. This matrix describes implementation,
not a completed validation claim; [testing](testing.md) records actual-data,
scripted SDL, native Metal and performance evidence separately. Human acceptance
remains `NOT_RUN` until the user's post-MAC14 playtest.

## Rule41 transport actors and normal inspection

Rule41 adds two authored actor kinds without changing any existing kind value,
profile role or saved state. Salt couriers use their latest unsettled physical
Salt trip sequence as the lifetime. The latest accepted trip remains visible
through its empty return until actual source settlement. Spices caravans use
the active paid order's monotone Caravan ID, independently of the fixed Mill
courier channel. Actual `CourierState.cargo` supplies both roles' load; the Food
cargo helper is not their ledger. An outward prepaid Spices order carries zero
until actual boundary loading. A returning caravan's destination is its Mill,
while the retained courier target still identifies its permanent gateway.

| Role | Admitted pixels / own geometry | Actual state authority |
| --- | --- | --- |
| Food / Hemp Grower | Existing authored person/tool/basket | Bound field, monotone Grower lifetime, real wait/work/harvest or instantaneous Hemp pickup, physical return |
| Plantation worker | Existing authored person/basket; known native source-specific walking registrations remain unadmitted | Bound source/plant, real pickup and return; no invented tending |
| Boat / fisher | Existing authored hull/fisher/net/load | Actual Boat ID, water edges, fishing work, cargo, dock unload |
| Hunter | Existing authored person/bow/load | Actual Hunter/prey IDs, pursuit, hunt work, Meat return and unload |
| Pig / pheasant / antelope | Existing distinct authored animals | Living ID/species and actual next/begun edge, never decorative population |
| Raw Food supplier/distributor | Existing admitted clip pixels; curated profession association remains unproved, mesh fallback | Current sole Food trip and typed cargo |
| Meal / Warehouse Food courier | Existing authored person/cart | Latest transfer sequence, twelve-kind cargo, target acceptance and empty/loaded return |
| Salt courier / Spices caravan | Own job-specific trolley/rack, person and visible real sacks; no Original role admitted | Latest active trip/order lifetime, actual empty/loaded cargo and physical outward/return edges |

The normal actor Inspector is prepared at publication. It shows owner, actual
task, current leg destination separately from retained target, real commodity
and amount, reservations, route progress and blockers. Source pause/fire/work
conditions do not claim that a physically continuing return has stopped. F1
retains detailed provenance and history. Selected routes copy at most256 real
remaining segments per actor; neither inspection nor drawing finds a new path.
Animal movement exposes only its actual saved next edge. Inspector text is
bounded to64 rows per actor within the existing58-descriptor limit.

Direction and pose still derive from saved edge/work counters. The new
transport meshes add no ambient clock or Original-sprite inference. Existing
lifetime checks prevent a selected or submitted old identity from becoming its
same-channel successor. The128-triangle,58-channel and asset/profile limits
remain unchanged. Rules40 and earlier retain their selectors, markers, text and
poses. Current implementation and matching runtime/native evidence are separate;
native mouse and human acceptance are not implied by scripted SDL.

Rule31's [physical Food Grower](original-economy/agriculture.md#physical-food-growers-agri-mac06)
has no qualified Original animation role. Its live shared courier channel draws
a green marker and `Grower*` label at the actual World feet, without the older
generic courier-ID offset; an idle channel has no body or position. Crop cargo
and reserved return come from the physical trip, never legacy cargo mirrors.
Submitted marker/label bounds use that same projection for normal selection and
open the owning Farm inspector. Existing painter occlusion remains effective;
a hidden body is not proof of visibility or field work. No walker profile schema,
asset admission or texture budget changes. Native/scripted checks are recorded
in [testing](testing.md#physical-food-growers-agri-mac06).

Rule32 adds a separately counted Hemp Grower with the same authored marker
presentation at its actual shared-navigator feet. The source-owned idle channel
has no actor or position. A monotone seasonal Hemp lifetime identifies each real
trip; selected markers open the actual paid source inspector. No Original
animation registration or walker schema is inferred from this fallback.

The JSON is an OpenEmperor convention, not an Emperor format. Each `image_index` is a **physical SG3 record number**, including record zero in numbering (zero itself is rejected). No runtime-table skip or packed graphic-ID conversion is applied. `archive` is relative to the selected game-data root. A frame's `foot_anchor` is measured in its decoded image pixels from the top-left to the chosen projected ground point. The anchor is chosen by visual inspection; SG3 animation offsets are not treated as verified pivots. Frame dimensions may differ.

```json
{
  "schema_version": 1,
  "mode": "curated_walker_preview",
  "role": "clay",
  "ticks_per_frame": 4,
  "evidence": "Locally inspected sprite sequence; preview speed and foot points chosen by eye",
  "frames": [
    {"alias": "a", "archive": "DATA/your-sprites.sg3", "image_index": 10, "foot_anchor": [12, 45]},
    {"alias": "b", "archive": "DATA/your-sprites.sg3", "image_index": 18, "foot_anchor": [11, 46]}
  ],
  "clips": {"pos_x": ["a", "b"]},
  "idle": "a"
}
```

Schema 1 remains supported exactly as before: its top-level `role` must be `clay`, and it loads into the Clay role only. It is never rewritten. Schema 2 groups independent visual sets under `roles`:

```json
{
  "schema_version": 2,
  "mode": "curated_walker_preview",
  "roles": {
    "clay": {
      "ticks_per_frame": 4,
      "evidence": "Locally inspected preview sequence",
      "frames": [{"alias": "a", "archive": "DATA/your-sprites.sg3", "image_index": 10,
                  "foot_anchor": [12, 45]}],
      "clips": {"pos_x": ["a"]},
      "idle": "a"
    }
  }
}
```

Schema-2 role keys are exactly `clay`, `pottery`, and `household`. Schema 3 keeps that structure and adds `fire_inspector`, with a bounded `clip_id` required for that role. Schema 4 additionally admits the `supplier` and `distributor` families, each requiring a bounded clip ID; historical role values and schema limits remain unchanged. The Food/Market display-flip scope is explicitly approved and implemented; [current ordinary-app and regression evidence](market-walker-visuals.md) is tracked separately. Schema 5 additionally admits optional `service` as append-only visual role 6, with a bounded clip ID and complete four animated directions; schemas 1–4 retain their exact contracts. [Service activation and ordinary-app evidence](service-walker-visuals.md) are tracked separately. Schema 6 adds optional `health_worker` as visual role 7, with a bounded clip ID and complete four animated directions; simulation HealthWorker remains value 11. [Health activation, budgets and ordinary-app evidence](health-walker-visuals.md) are tracked separately. Each role has its own aliases, clip order, idle frame, and tick rate. The runtime chooses a role solely from `CourierState.role`, never CourierId. `None` has no visual role. The same physical SG3 AssetId can be used in several roles; its decoded RGBA and SDL texture are shared globally while foot anchors remain per-role/per-frame.

Supplier/Distributor frames in schemas 4–6, Service frames in schemas 5–6 and HealthWorker frames in schema 6, accept optional `"flip_x": true` or `false`; omission means false. It is a strict boolean. Unknown schema-4/5/6 frame fields, including misspelled transforms, reject activation. A schema-4 Service role is invalid; schemas 5–6 do not allow flips on core or Inspector frames. The physical record remains a supported native unmirrored Sprite; the field never permits an SG3 mirror-reference record. Schemas 1–3 keep their exact unflipped behavior. The stored `foot_anchor` already belongs to the displayed image and is never transformed again: a native continuous X anchor `ax` reflected in width `W` is `W-ax`. A reflected cached-alpha lookup instead maps an integer displayed column `i` to native column `W-1-i`. F3 uses the same horizontal-only zero-angle SDL draw as live figures, while unflipped submissions retain their existing path. Reflected aliases share their native image and texture without new pixels, uploads, rotation, vertical flip or inferred missing directions.

`pos_x`, `neg_x`, `pos_y`, and `neg_y` refer to changes in storage-grid coordinates, not claimed compass directions. For roles whose schema permits incomplete clips, omit an unverified direction in a custom profile; it displays a marker with `W?` while moving on that edge. Schema-5 Service and schema-6 HealthWorker require all four animated directions. A stopped or waiting legacy courier displays the static `idle` frame. FireInspector, Service, HealthWorker and the Food/Market families may face their retained next edge with that direction's first static frame while waiting; idle/no-edge still uses its idle alias. The current path edge determines direction, including a protected edge still being traversed after a road removal. The animation chooses `clip[(world_tick / ticks_per_frame) % clip.size()]` for the selected role; the tick duration and global cycle origin are preview choices, not recovered original timing. The additional role-colored Cargo rectangle and its auxiliary sprite hit are F1-only for configured sprites. The actual Courier Inspector remains available normally; fallback/F2 markers retain their existing Cargo diagnostic. The cargo-free Inspector, Service and HealthWorker receive none. See [the ground/cargo correction](rendering/road-ground-occlusion.md).

The loader accepts at most 1 MiB of JSON, the historical schema-1/2 role limits or four schema-3/six schema-4/seven schema-5/eight schema-6 roles, 256 frame aliases for schemas 1–5 or 320 for schema 6, and 256 distinct physical assets **across all roles**, 64 entries per direction clip, and 64 MiB of globally deduplicated RGBA. Each role requires a 1–1000 tick rate, at least one moving clip, and an idle alias belonging to that role. An Inspector needs visible decoded frames and at least two different prepared images in each configured direction. Schema-5 Service and schema-6 HealthWorker additionally require all four directions; reflection alone does not count as two different native gait images. Duplicate JSON keys are rejected. It checks the SG3 and derived `.555` paths against the canonical data root, including symlinks, uses the shared bounds-checked SG3 loader, and uploads each distinct selected frame once before the preview is active. Invalid explicit custom profiles reject activation, leaving a running sandbox intact. All walkers enter the shared ground-depth painter. Its whole-image overlap is a preview convention, not proven original-game occlusion. No custom manifest or decoded pixel enters sandbox saves or the app bundle; built-in metadata is packaged through normal resource resolution.

Automatic FireInspector activation applies to City-v12 through City-v16 and uses a separate schema-3 supplement containing only that role, with all four complete animated directions. Older production sessions retain their existing asset counts. It shares core physical assets and the unchanged global budgets; failed optional preparation preserves valid core walkers and a named Inspector marker fallback. Explicit custom walker selection disables automatic supplementation, including for old profiles; a declared schema-3 custom Inspector remains available for manual/F3 inspection. See [the Inspector contract, current activation status and evidence](fire-inspector-visuals.md).

Automatic Food/Market activation uses the independently fingerprinted SprMain2 pair and the complete schema-4 `market-walkers.json` supplement. Supplier serves actual Farm/ Warehouse inbound roles and legacy direct Food; Distributor serves the two Market-to-House roles. Missing/bad optional metadata, dependency mismatch, incomplete clips, failed asset preparation or insufficient budgets retain named markers without discarding core/Inspector/flame presentation. Explicit custom walkers are never supplemented. See [the selected original native sequences and reflected display anchors](reverse/market-walker-visual-audit.md).

Automatic Service activation uses the independently fingerprinted SprMain pair and separate complete schema-5 `service-walker.json` supplement. It adds 48 aliases/24 native images/160,668 bytes to the unchanged core/Inspector/Market set, for 240 aliases/152 images/1,204,048 bytes. Failed preparation retains named Service markers and all other prepared roles. Actual Service IdleAtWorkshop hides centrally; outbound/return/wait remain visible regardless stock, cargo, coverage, tax, staffing or owner pause. Only existing actual arrival grants coverage. See [the Service contract and audit](service-walker-visuals.md).

Automatic Health activation uses the independently fingerprinted SprMain pair and separate schema-6 `health-walker.json` supplement, for City-v15/16 only. It adds 48 aliases, 24 native images and 154,160 logical RGBA bytes: the complete configuration measures 288/320 aliases, 176/256 physical images and 1,358,208 bytes under the unchanged 64 MiB limits. This measured twelve-phase sequence justifies the versioned alias increase; standalone schemas 1–5 and aggregates remaining below schema 6 retain their exact 256 bound. Existing optional supplements appended to a merged schema-6 profile share its 320 bound. Removing Health retains schema 6 while the remaining aliases exceed 256, avoiding a false historical-schema label. Fully prepared Fire may evict Health first, then Service, Market and Inspector; failed staging evicts nothing. Independent optional failures retain named Health markers and foreign texture identity. Custom walkers receive no supplements. Actual Idle hides centrally, interrupted trips are static at their real position, and only actual House arrival cures or grants protection. See [the Health contract and test starter](health-walker-visuals.md).

For a selected profile, F3 opens a bounded clip inspection panel over the sandbox. `V` cycles all twelve visual roles, showing `UNCONFIGURED` for a missing one. `Q` cycles storage directions, `C`/`E` select the previous/next configured frame without advancing the World, `X` switches 1×/4× nearest-neighbor display, and `B` switches dark/light backgrounds. The panel shows role, archive, physical record, frame size, effective foot anchor/flip, tick rate, short evidence, full image boundary, and projected ground point. F2 remains the separate live sprite/marker toggle. The panel does not change the simulation's tick-bound animation.

Schema7 accepts a clip as the historical alias array or as exactly
`{"frames":["native-a","native-b"],"flip_x":true}`. The aliases still name
native decoded images; the extra reflection changes their displayed feet as
`width−foot_x` and composes with a legacy frame flip using XOR. Optional strict
boolean `idle_flip_x` does the same for the static idle alias. All four animated
directions are required in every schema7 role. Unknown top-level, role, frame,
direction and transform fields reject activation. The existing320 total named
aliases,256 physical images,64 entries per clip and64-MiB logical RGBA limits
also apply to schema7. Unchanged old schemas do not acquire these transforms.
Built-in source-qualified family admission additionally checks the actual
resource registrations, phase/stride, physical records, directions and explicit
authored anchors before publication; generic custom metadata makes no Original
profession claim.

The ordinary RGB555 decoder still represents source value `0x7c00` as opaque red. A separately verified presentation step applies only to Omega Sprite records whose SG3 byte 59 is nonzero and which have no separate alpha stream. It converts exact decoded `0x7c00` markers to straight RGBA black with alpha 128 once while the profile is loaded. SDL source-over then darkens the destination to approximate the original RGB555 blitter's per-channel floor-half operation. No per-frame pixel scan occurs, nearby red shades stay unchanged, and the rule is not applied to Type-30 images. The RGBA blend can differ by one quantization step from the original 5-bit operation; this is a presentation limitation rather than a file-format reinterpretation.

The local `DATA/SprMain.sg3` preview currently uses four independently selected four-frame clips: `neg_x` 109/117/125/133, `neg_y` 110/118/126/134, `pos_x` 111/119/127/135, and `pos_y` 112/120/128/136. Their four-phase sequence, foot contacts, and loop were visually checked at 4×; their speed remains the chosen four ticks per frame. The local JSON stays ignored under `.local/visuals/`. These physical IDs identify a related figure in the user's data, not a proven Emperor Clay-courier registration. The shadow-marker source, verified composition path, counts, and limits are recorded separately in [the research log](reverse/research-log.md).

A separate ignored local schema-2 profile currently adds Pottery-preview records `217/225/233/241`, `218/226/234/242`, `219/227/235/243`, `220/228/236/244`, and Household-preview records `433/441/449/457`, `434/442/450/458`, `435/443/451/459`, `436/444/452/460`, in `neg_x`, `neg_y`, `pos_x`, `pos_y` order. Both use 4 ticks/frame as an OpenEmperor choice. Their per-frame anchors are recorded in `.local/visuals/walkers-v2.json`; see the [research log](reverse/research-log.md) for evidence and limits. Neither series proves an original Emperor profession assignment.

The separately activated built-in schema-3 Inspector uses all twelve phases of those four SprMain columns, `433 + direction offset + 8×phase`, with its own explicit common-foot anchors and two ticks/frame. Its 48 images share 16 core Household pixels, adding 32 images/193,944 logical RGBA bytes for 80 globally shared walker images/506,868 bytes. Household's older anchor/cadence choices remain exact. Original human pixels and ordered walking are supported; profession, feet and timing are curated. See [the complete A/B/C audit](reverse/fire-inspector-visual-audit.md) and [normal-app/gate acceptance and test starter](fire-inspector-visuals.md).
