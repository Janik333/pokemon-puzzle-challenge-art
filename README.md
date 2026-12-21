<img src="amphy.png" width="360"/><

This art I re-created from Pokemon Puzzle Challenge, where it was unused, need a gameshark like code to access the debug menu where you can see this and seven others.

I wanted to have a better understanding of how it was achieved on GameBoy Color under its limitations.
(limitations like 4 colours per tile, 8 bg palettes, 8 sprite palettes, overlaying sprites on the bg to get more than 4 colours per tile, x limit sprites per scanline, etc)

There is a gradient effect used on the sky and water, that effect isn't possible in default GBStudio.
When I started recreating it, i didn't know that was a thing, I assumed it was done with sprites over bg, I eventually realised that it couldn't be that way.

Knowing a bit about how retro games were rendered, I started to wonder if it was possible to change a colour on a palette between scanlines, sure enough that was the answer here. I found a GBStudio plugin ("Background Gradient FX" by Pau Tomàs) for gradients but needed to modify it to have multiple gradients, and being able to choose which scanlines they start and end.