# Unreal Progression Balancer

An Unreal Engine editor plugin for simulating item progression and exploring balance changes in a crafting-based dungeon. A designer specifies a target challenge for each level and the values the optimizer may change. The tool simulates players, searches for tuning that better matches the target, then lets the designer review and apply a proposal.

This is a personal tools-engineering project built in C++ and Slate. The plugin runs entirely in the editor and has no dependency on the original game project.

![Expanded ten-level optimization proposal](Docs/expanded-proposal.png)

## Quick start

**Requirements:** Unreal Engine 5.8 and a C++ toolchain supported by that engine. The source has been developed on Windows.

### Try the included demo project

1. Clone or download this repository.
2. Open `BalancerDemo.uproject`. If Unreal prompts to build the missing modules, choose **Yes**. If it asks for an engine, select your installed UE 5.8.
3. In the editor, open **Tools > Progression Balancer**.
4. Click **Run simulation**. The default Expanded sample contains ten dungeon levels, randomized encounters and loot.
5. Select another player type, then click **Move toward curve** to generate a proposal for that type.
6. Examine the changed values, per-level outcomes, P90 challenge and quit rates. Click **Accept changes** to apply a proposal or run again to discard it; Ctrl+Z undoes an accepted change.

The samples are temporary copies. Selecting a sample starts it from its original values, and no project asset is modified.

### Install in an existing Unreal project

1. Close the editor.
2. Copy the folder `Plugins/ProgressionBalancer` from this repository into the destination project's `Plugins` folder. The descriptor should be at `YourProject/Plugins/ProgressionBalancer/ProgressionBalancer.uplugin`.
3. Open the destination project and enable **Progression Balancer** in **Edit > Plugins** if necessary. Restart and compile when prompted.
4. Open **Tools > Progression Balancer**.

The plugin includes all sample data in C++, so it requires no marketplace assets or game content. The included demo project is a minimal host, and the same plugin folder can also be built as part of an existing game project.

## Use your own data

The demo project includes a saved `DA_ExampleDungeon` asset ready to select. To create your own, in the Content Browser choose **Add > Data > Data Asset** (or search for Data Asset), then pick **Dungeon Tuning Asset**. Name and save the asset. New tuning assets begin with the Expanded sample. The asset also exposes Reset to Draft, Reset to Race (Benchmark), and Reset to Expanded actions for replacing its tuning. Pick your asset in the tool under **Or choose a saved tuning asset**. You can edit it directly in the tool and save the project asset using Unreal's normal save workflow.

| Data | What to configure |
| --- | --- |
| Enemies | Count per room, health, armor, hit damage, material drops |
| Gear | Weapon family, damage, swing speed, defensive effects, gear tier, material costs |
| Levels | Enemy probability mix (must total 1), scaling, found materials, chest gear tier, target challenge and allowed drift |
| Players | Equipment choice behavior, caution, starting health and materials, healing and trip limits |
| Random world | Enemy mix variation and chest chance (0 to 1) |
| Search | Players per try, maximum tries, allowed tuning fields and their minimum/maximum integer values |

### Define the optimization problem

- Set **Target Challenge** on each level. A value of `1.0` represents an expected trip cost equal to the player's available health budget (including carried heals). Higher values represent harder arrivals.
- Use **Allowed Drift** to define how far the actual average can deviate before the level is marked too hard or too easy.
- Configure **Knobs** with a kind, target name, minimum and maximum. Recipe cost knobs also require a material name.
- Choose a player type and a sample size. Larger crowds reduce sampling noise but take more time.
- Run the baseline and search. The optimizer varies the permitted integer values one step at a time and keeps the best improvement per round until no improvement is found or the try budget is exhausted.

Optimization uses the selected type's mean challenge curve. P90, first-trip clearance and simulated quit rates support the designer's review. Choosing a different type starts a new analysis of the current settings.

The Expanded sample defaults to 500 players per evaluation and 160 candidate evaluations. The smaller samples use 1,000 players and 200 candidates. These limits are editable.

**Set a target and rerun.** In this example, the desired challenge for Iron Tunnels (level 4) is changed from 1.05 to 0.90. Clicking **Run simulation** refreshes the dashed target line and the level verdicts. The estimated challenge stays at 1.25 because the combat and item data have stayed the same. This exposes the gap the designer wants to close.

![Editing the level 4 target and running the simulation](Docs/set-target.gif)

### Interpret the results

| Metric | Meaning |
| --- | --- |
| Mean challenge | Average expected cost of a trip at arrival divided by available health budget |
| Target challenge | Desired difficulty on that level |
| Curve distance | Root mean square error across the level averages; smaller is better |
| P90 challenge | The 90th percentile among arriving players; approximately 10% experience greater challenge |
| Arrivals | Number of simulated players who reached that level |
| First-trip clear rate | Fraction of players arriving at the level who clear it on the first trip |
| Quit rate | Fraction of those arriving who exhaust the configured trip limit |
| Side effects | A previously on-target level moves outside its allowed drift, or a displayed quit rate increases |

## Sample datasets

| Preset | Levels | Enemies | Gear | Purpose |
| --- | ---:| ---:| ---:| --- |
| Draft | 5 | 3 | 16 | Small reference dungeon and regression data |
| Benchmark | 5 | 3 | 16 | Repeatable planted balancing problem |
| Expanded | 10 | 7 | 26 | Five gear tiers, more materials, new enemies, randomized distributions and chest loot |

### Suggested demo

#### Compare player behavior

Select **Benchmark**, run as Planner, then select Chaser. Planners choose gear based on expected combat cost, while Chasers prefer the displayed power number. On the same reference dungeon with 1,000 simulated players, level 1 first-trip clears fall from approximately 96% for Planners to 41% for Chasers. This helps reveal balancing problems that depend on player decision-making.

![Switching from Planner to Chaser changes the simulated curve and outcomes](Docs/compare-player-types.gif)

#### Generate a tuning proposal

Click **Move toward curve** to test the permitted tuning values. The search evaluated 58 candidate configurations for Chasers, reducing the distance from the target from 0.203 to 0.047 in about two seconds. The teal line is the proposed curve, and the results list shows the exact changes to combat, loot and crafting costs.

![Running the bounded search and previewing the proposed challenge curve](Docs/generate-proposal.gif)

#### Review and apply changes

The proposal also reports tradeoffs. Level 5's modeled quit rate rises from 16.1% to 18.8%, despite the improved average curve. Review these outcomes before clicking **Accept changes**. The tool refreshes the current curve immediately, and Ctrl+Z restores the previous settings and results.

![Accepting a tuning proposal and undoing the changes](Docs/accept-and-undo.gif)

#### Explore the expanded dungeon

Switch to **Expanded** to see the longer progression and the effects of randomized encounters, crafting opportunities and chest drops. A 200-player test per archetype produced these counts of players reaching the final level.

| Planner | Chaser | Loyalist | Gambler |
| ---: | ---: | ---: | ---: |
| 160 / 200 | 150 / 200 | 32 / 200 | 3 / 200 |

These are simulated arrivals on the supplied sample.

In a separate 500-player Planner run of the Expanded dataset, the search evaluated 160 candidates (80,000 candidate player journeys) in 45.2 seconds on the development machine. Four proposed changes reduced curve distance from 0.280 to 0.123. The number of players reaching Drake Sanctum rose from 382 to 478, and the level's modeled quit rate fell from 92.9% to 57.7%. Ash Caldera's P90 increased from 1.56 to 2.09 despite a lower average, illustrating why distribution statistics and arrivals matter.

See the [baseline screenshot](Docs/expanded-before.png) and [proposal screenshot](Docs/expanded-proposal.png). For a quick exploration, use 100 players and 80 tries; the full Expanded defaults provide a larger comparison.

### Search budget and sample size

The following Expanded runs used the same starting data and 500 Planner seeds per candidate.

| Max tries | Search time | Curve distance (lower is better) | Final-level arrivals | Final-level modeled quit rate |
| ---: | ---: | ---: | ---: | ---: |
| 160 | 45.2s | 0.280 to 0.123 | 382 to 478 | 92.9% to 57.7% |
| 320 | 85.2s | 0.280 to 0.081 | 382 to 489 | 92.9% to 45.0% |

The 320-try proposal brought nine of ten levels within the target tolerance. See the [larger search screenshot](Docs/expanded-320-proposal.jpg). Both searches reached the evaluation cap. Increasing Max Tries gives the local search more evaluations, until it reaches the cap or finds no improving move within the knob bounds.

Players Per Try controls the sample used to estimate each candidate's results. Increasing it can reduce sampling noise and costs more computation. Re-evaluating the original and 320-try tuned data with 1,000 Planners produced curve distances of 0.278 and 0.080, respectively, and final-level quit rates of 93.4% and 43.1%. The 1,000-player run includes the original 500 seeds plus 500 additional seeds. An independent seed set would provide a stronger validation.

The four player archetypes are Planner (chooses the lowest expected health cost), Chaser (prefers high displayed power), Loyalist (favors a weapon family) and Gambler (takes risks and rarely retreats).

The Expanded scenario follows the player through an entrance, wildwood, caves, tunnels, crypt, foundry and volcanic depths. Silver, steel, silk and obsidian unlock new crafting options. Encounter mixtures and chest drops vary between seeded runs, so players can arrive with different equipment and resources.

## How it works

```mermaid
flowchart LR
    A[Dungeon data and target curve] --> B[Seeded player simulations]
    B --> C[Level statistics]
    C --> D[Curve distance]
    D --> E[Bounded tuning search]
    E -->|Evaluate candidate| B
    E --> F[Preview changes and risks]
    F --> G[Designer accepts or discards]
```

The simulation models combat through estimated health costs, material drops, inventory, crafting, retreat, healing, chest loot and progression between levels. The same seeds are used while scoring candidates, making comparisons reproducible. The asynchronous search operates on copies of the tuning data; the editor thread publishes the results and applies accepted changes through an undoable transaction.

The model uses representative player behavior and synthetic sample content. It is intended to accelerate balancing decisions and help direct playtesting. Actual player retention, combat feel, and production telemetry require validation with a playable game and real players.

### Adapt the model

The included rules are a starting point for a crafting-based dungeon. The source files are in `Plugins/ProgressionBalancer/Source/ProgressionBalancerEditor/Private/CurveTool`.

| File | Responsibility |
| --- | --- |
| `DungeonTypes.h/.cpp` | Editable tuning schema, validation and sample data |
| `FightMath.cpp` | Estimated combat and trip costs |
| `SimulatedPlayer.cpp` | Gear selection, crafting, healing, loot, retreat and survival |
| `DungeonSimulator.cpp` | Seeded journeys and per-level summaries |
| `CurveSearch.cpp` | Bounded candidate evaluation |
| `SCurveToolWindow.cpp` / `SCurveChart.cpp` | Designer-facing analysis, proposal review and visualization |

For a real game, map your item, encounter, economy and progression data into the tuning schema and adapt the player policies and fight-cost formula to your mechanics. Compare the simulator against actual playtest outcomes before relying on its recommendations.

## Run automated checks

The standalone Windows build passed all 15 automation checks, including the expanded dataset, cohort selection, validation, simulation and bounded search.

In the cloned demo project, with that editor closed, run the following from PowerShell. Change the engine path to match your installation.

```powershell
.\TestPlugin.ps1 -EngineRoot "D:\Epic Games\UE_5.8"
```

Or open the Unreal Automation test window, search for ProgressionBalancer, and run all matching tests.

### Console commands

Enter these in Unreal's Output Log command box. Presets are `Draft`, `Benchmark`, or `Expanded`; custom assets use a complete object path such as `/Game/Balance/DA_MyDungeon.DA_MyDungeon`.

```text
CurveTool.Simulate Expanded 0
CurveTool.Simulate Expanded 1
CurveTool.Search Benchmark 0
CurveTool.OnePlayer 1 Expanded
CurveTool.Fights Expanded
```

Player type indices are zero-based. The bundled types are Planner 0, Chaser 1, Loyalist 2, Gambler 3.

## AI Disclaimer

The simulator, fight math, initial search and core editor workflow were implemented by myself as a personal Unreal C++ portfolio project. AI was used for initial test data and creating tickets, tutoring of unfamiliar concepts, final review, and this standalone packaging preparation.
Also it made the clips and instructions used in this ReadME.

## License

MIT. See [LICENSE](LICENSE).
