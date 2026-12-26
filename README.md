# Homestead Add-ons

Three independent plugins for offline play. Install any combination.

- [Evenings 0.12.28](https://github.com/novaaaax/homestead-addons/releases/download/v1.2.0/Evenings-0.12.28.zip) adds shared rest and a nighttime routine for Queen bed 6/6.
- [RackBar 1.2](https://github.com/novaaaax/homestead-addons/releases/download/v1.0.0/RackBar-1.2.zip) adds gym equipment and a moving barbell to the full squat cage.
- [FridgeStock 1.1](https://github.com/novaaaax/homestead-addons/releases/download/v1.1.0/FridgeStock-1.1.zip) fills the shelves of a matching refrigerator at Belville House.

Check the downloads against [SHA256SUMS.txt](https://github.com/novaaaax/homestead-addons/releases/download/v1.2.0/SHA256SUMS.txt) using Get-FileHash on Windows.

## Installation

For Windows x64 with VODKA, game 1.0.2.1 and Homestead (https://git.gtahub.st/seven/homestead). FridgeStock 1.1 was tested with ViceHook 0.34.0 and Homestead 0.4.1. RackBar 1.2 was originally tested with ViceHook 0.3.4. Install the prerequisites separately. Close the game and back up your saves. Extract the ZIP and put the .asi beside ViceHook.dll in the launcher's mods folder. Start the game and enable the plugin if prompted. To uninstall, close the game and remove just that .asi.

These add-ons reference objects already in the game. No saves, game assets or third-party binaries are included. They read the Homestead layout without editing it. All three plugins read the local Homestead log to find furniture. RackBar also checks for workout events.

## Evenings 0.12.28

Tested at Belville House with Homestead 0.4.1 and ViceHook 0.34.0. Assign the other protagonist to **Lives here**, place Queen bed 6/6 and keep the long sides clear. Face the mattress from the open side and choose **Rest** beside the lightning bolt. Once settled, use the phone, choose a wake time or get up. Joining your partner can earn one relationship point when the pink heart appears. Set RelationshipPoints=0 under [Evenings] in mods\Evenings.ini to turn off the bonus.

The ZIP includes the controls and settings in README.txt. The interactive phone still uses the right hand while open and can clip. The left-hand grip returns after closing it during shared rest. Other beds keep Homestead's usual controls.

## RackBar 1.2

Place the full cage, Weight rack 1 of 7, and leave clear space in front. The plugin adds two hooks, a loaded bar and 19 spare plates using the Ajax Gym arrangement. Wait for the equipment to appear, approach the cage and use the usual Squats prompt. The game controls workout availability, including cooldowns. The displayed plates stay fixed as you change weight.

Tested with Jason on the full cage through pickup, a squat and reracking. A full ten-rep set was not verified. Variants 2 and 7 get a bar but support for the exercise prompt varies. Use the full cage for workouts.

## FridgeStock 1.1

Use the animated Homestead refrigerator (model 4ab6e467100191dc) at Belville House. The plugin picks the matching placed fridge closest to the original kitchen within 15 metres. Other models and homes are outside its scope. When Homestead reloads the fridge, the food and drinks return automatically. Allow several seconds for the items to load, then open the door normally. To upgrade from 1.0, close the game and replace FridgeStock.asi in the mods folder. No new save or fridge purchase is needed.

The upper shelf contains 11 cans. The lower shelf holds nine bottles and two packaged turkey sandwiches. The display is cosmetic and stays stocked independently of your inventory. Avoid combining it with another decoration pack targeting the same fridge.

## Source and credits

C++ source included for inspection. To rebuild, use a Windows x64 C++17 compiler with the ViceHook SDK headers and import library. This is an unofficial project independent of the game publisher and the Homestead and ViceHook teams. Selected native identifiers adapted from GTA VI NativeDB, ScriptHook VI contributors (https://github.com/modpapi/scripthook-vi) under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/).