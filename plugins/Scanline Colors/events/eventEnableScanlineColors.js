export const id = "SLC_EVENT_ENABLE";
export const name = "Enable Scanline Colors";
export const groups = ["Scanline Colors"];

export const fields = [
    {
        label: "Turns on the scanline color changes. Changing scene turns them off again. Which palettes and palette color are changed is set in Project Settings > Scanline Colors.",
    },
];

export const compile = (input, helpers) => {
    const { _callNative } = helpers;
    _callNative("slc_enable");
};
