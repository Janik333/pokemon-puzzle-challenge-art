export const id = "PT_EVENT_CLEAR_GRADIENT";
export const name = "Clear Background Gradient FX";
export const groups = ["Plugin Pak"];

export const fields = [
    {
        label: "Removes a gradient set with Init Background Gradient FX Colors. Gradient 0 clears all of them.",
    },
    {
        key: "slot",
        label: "Gradient (0 = all)",
        type: "number",
        min: 0,
        max: 4,
        defaultValue: 0,
    },
];

export const compile = (input, helpers) => {
    const { _callNative, _stackPushConst, _stackPop } = helpers;
    const slot = input.slot === undefined || input.slot === "" ? 0 : Number(input.slot);
    _stackPushConst(slot);
    _callNative("clear_gradient");
    _stackPop(1);
};
