# Bionicle-Heroes-Build-Your-Toa
Repository for the Bionicle Heroes tool Build Your Toa, which allows you to construct a custom Toa out of prefab parts and then save your changes without having to mod it yourself

This tool allows you to create your own Toa from preset head models and body textures sourced from various Bionicle Heroes mods. This will allow you to create a custom Toa without modding knowledge!

To use this tool:
1. First, set the file path to your Bionicle Heroes game directory
2. Select which Toa you'd like to modify
3. Select a body texture
4. Select a head model
5. Click "save customization"
6. Run the game!

If you want to use head or body textures across all Toa, not just the colour-appropriate ones, tick on the "show all parts" box.

If you're a modder and would like to add your own textures or head models to this tool, you will need to add new lines to the tool's config files. These can be found in the Bodies and Heads folder. You will also need to add a raw .dds in a format already prepared for Bionicle Heroes (DXT3 compression) and compatible head .HGP file. An example body config line looks like this: 

hordika_matau_body.dds,Hordika Matau Body,Kongu

Breaking it down into more detail:
hordika_matau_body.dds - this is the name of the DDS file to load. Note that this tag MUST include the file type (.dds)!
Hordika Matau Body - this is the text as it appears in the tool UI
Kongu - this is the Toa this is designed for (can be overidden in the tool)

This is an example of a head config line: 

kongu_movn.hgp,Kongu MOVN head,Kongu

The info above is the same, except this time the file type needs to be .hgp.

If your Toa doesn't align to one of the six elements, instead of naming it after one of the six Toa, you can add the "Wildcard" label instead. We use this for Voriki. For example:

voriki_body.dds,Voriki Body,Wildcard

Now, the user will only see these parts if they tick on "enable Wildcard Toa" in the tool.

# Contributing

If you'd like to contribute Toa parts, please read the syntax above. Then, you can initiate a pull request with the parts you'd like to merge in. I'll approve it once I've verified it works on my end!

# Creation

This tool is coded in C++ and runs on Qt. It was coded with help (a lot of it, in fact) from Google Gemini. Functions for DDS texture injection were adapted from the NU20-Editor by Hexadecimal Mantis.