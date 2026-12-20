# hUGEDriver

`lib/hUGEDriver.o` is SuperDisk's hUGEDriver 6.x, assembled for GBDK.

- Upstream: https://github.com/SuperDisk/hUGEDriver
- License: public domain
- Header used by the game: `src/hUGEDriver.h`
- Rebuild (needs rgbds 0.6-0.8 and Python):

```
rgbasm -I lib/hUGEDriver-include -DGBDK -o lib/hUGEDriver.obj lib/hUGEDriver.asm
python3 lib/rgb2sdas.py -b 0 -o lib/hUGEDriver.o lib/hUGEDriver.obj
```

The committed `.o` is what `make` links, so a normal ROM build only needs GBDK.
