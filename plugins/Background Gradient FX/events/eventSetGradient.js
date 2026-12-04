export const id = "PT_EVENT_SET_GRADIENT";
export const name = "Init Background Gradient FX Colors";
export const groups = ["Plugin Pak"];

const colorField = (key, label) => ({
    key,
    label,
    type: "number",
    max: 31,
    min: 0,
    defaultValue: 15,
});

export const fields = [
    {
        label: "Set a gradient between two screen lines (Y 0-143). Use a different Gradient number for each band, e.g. 1 for the sky and 2 for the water.",
    },
    {
        key: "slot",
        label: "Gradient",
        type: "number",
        min: 1,
        max: 4,
        defaultValue: 1,
    },
    {
        type: "group",
        fields: [
            {
                key: "startY",
                label: "Start Y",
                type: "number",
                min: 0,
                max: 143,
                defaultValue: 0,
            },
            {
                key: "endY",
                label: "End Y",
                type: "number",
                min: 0,
                max: 143,
                defaultValue: 143,
            },
        ],
    },
    {
        type: "group",
        fields: [
            {
                label: "From",
            },
            colorField("r0", "R"),
            colorField("g0", "G"),
            colorField("b0", "B"),
        ],
    },
    {
        type: "group",
        fields: [
            {
                label: "To",
            },
            colorField("r1", "R"),
            colorField("g1", "G"),
            colorField("b1", "B"),
        ],
    },
];

const num = (value, fallback) =>
    value === undefined || value === null || value === "" ? fallback : Number(value);

export const compile = (input, helpers) => {
    const { _callNative, _stackPushConst, _stackPop } = helpers;
    // Defaults keep events created with the old version of the plugin
    // working as a single full-screen gradient
    const slot = num(input.slot, 1);
    const startY = num(input.startY, 0);
    const endY = num(input.endY, 143);
    const r0 = num(input.r0, 15), g0 = num(input.g0, 15), b0 = num(input.b0, 15);
    const r1 = num(input.r1, 15), g1 = num(input.g1, 15), b1 = num(input.b1, 15);

    _stackPushConst(slot);
    _stackPushConst(startY);
    _stackPushConst(endY);
    _stackPushConst((b0 << 10) | (g0 << 5) | r0);
    _stackPushConst((b1 << 10) | (g1 << 5) | r1);
    _callNative("build_gradient");
    _stackPop(5);
};
