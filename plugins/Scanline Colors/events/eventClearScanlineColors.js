export const id = "SLC_EVENT_CLEAR";
export const name = "Clear Scanline Colors";
export const groups = ["Scanline Colors"];

const notAll = [{ key: "all", eq: false }];

export const fields = [
    {
        label: "Removes color changes made with Set Scanline Color: all of them, or only the one starting at Start Y.",
    },
    {
        key: "all",
        label: "Clear all",
        type: "checkbox",
        defaultValue: true,
    },
    {
        key: "startY",
        label: "Start Y",
        type: "number",
        min: 0,
        max: 143,
        defaultValue: 0,
        conditions: notAll,
    },
];

export const compile = (input, helpers) => {
    const { _callNative, _stackPushConst, _stackPop } = helpers;
    const line = input.all === false ? Number(input.startY ?? 0) : -1;
    _stackPushConst(line);
    _callNative("slc_clear");
    _stackPop(1);
};
