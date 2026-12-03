# Oxanium wheel label and service integration

RAC1 uses a wheel-relative 14-unit Oxanium gameplay label with a 22-unit vertical offset. The Python atlas generator is GPL-3.0-only (see LICENSE.font-generator-GPL-3.0.txt); the native EQS adapter remains MIT. The Oxanium OFL notice is bundled. Runtime API 1.41+ enables image rendering; earlier runtimes fall back to native text.

With OpenRAC API 1.42+ and compatible Weapon Wheel Pause 2.0.1, the two mods discover versioned services after loading. EQS owns assignments and Weapon Wheel Pause owns its own wheel and matching label. Both load orders were tested on Windows NTSC-U. Other operating systems still require gameplay testing.
