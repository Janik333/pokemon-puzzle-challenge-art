export const id = "SLC_EVENT_SET_COLOR";
export const name = "Set Scanline Color";
export const groups = ["Scanline Colors"];

const gradientOn = [{ key: "gradient", ne: false }];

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
        label: "Changes the color from screen line Start Y (0-143). With Gradient ticked it fades to the To color by End Y; unticked it is a hard change. The color is held until the next change. Up to 16 changes at once; more are ignored. Which palettes and palette color are changed is set in Project Settings > Scanline Colors.",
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
                key: "gradient",
                label: "Gradient",
                type: "checkbox",
                defaultValue: true,
            },
        ],
    },
    {
        key: "endY",
        label: "End Y",
        type: "number",
        min: 0,
        max: 143,
        defaultValue: 143,
        conditions: gradientOn,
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
        conditions: gradientOn,
        // Conditions are also set per field in case the group's are ignored
        fields: [
            {
                label: "To",
            },
            colorField("r1", "R"),
            colorField("g1", "G"),
            colorField("b1", "B"),
        ].map((field) => ({ ...field, conditions: gradientOn })),
    },
];

const num = (value, fallback) =>
    value === undefined || value === null || value === "" ? fallback : Number(value);

export const compile = (input, helpers) => {
    const { _callNative, _stackPushConst, _stackPop } = helpers;
    const isGradient = input.gradient !== false;
    const startY = num(input.startY, 0);
    const r0 = num(input.r0, 15), g0 = num(input.g0, 15), b0 = num(input.b0, 15);
    const from = (b0 << 10) | (g0 << 5) | r0;

    // A hard change is a one-line band whose color is held until the next change
    let endY = startY;
    let to = from;
    if (isGradient) {
        endY = num(input.endY, 143);
        const r1 = num(input.r1, 15), g1 = num(input.g1, 15), b1 = num(input.b1, 15);
        to = (b1 << 10) | (g1 << 5) | r1;
    }

    _stackPushConst(startY);
    _stackPushConst(endY);
    _stackPushConst(from);
    _stackPushConst(to);
    _callNative("slc_set_color");
    _stackPop(4);
};
