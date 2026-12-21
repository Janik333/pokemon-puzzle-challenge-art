export const id = "SLC_EVENT_DISABLE";
export const name = "Disable Scanline Colors";
export const groups = ["Scanline Colors"];

export const fields = [
    {
        label: "Turns off the scanline color changes and restores the scene's palette colors. The changes are kept for the next Enable.",
    },
];

export const compile = (input, helpers) => {
    const { _callNative } = helpers;
    _callNative("slc_disable");
};
