.pragma library

// Same as DisplaykeyMap in shortcutmodel.h.
const displayKeys = {
    "exclam": "!", "at": "@", "numbersign": "#", "dollar": "$", "percent": "%",
    "asciicircum": "^", "ampersand": "&", "asterisk": "*", "parenleft": "(",
    "parenright": ")", "underscore": "_", "plus": "+", "braceleft": "{", "braceright": "}",
    "bar": "|", "colon": ":", "quotedbl": "\"", "less": "<", "greater": ">", "question": "?",
    "minus": "-", "equal": "=", "brackertleft": "[", "breckertright": "]", "backslash": "\\",
    "semicolon": ";", "apostrophe": "'", "comma": ",", "period": ".", "slash": "/", "Up": "↑",
    "Left": "←", "Down": "↓", "Right": "→", "asciitilde": "~", "grave": "`", "Control": "Ctrl",
    "Super_L": "Super", "Super_R": "Super"
}

function clean(accels, joiner) {
    return accels.replace(/</g, "").replace(/>/g, joiner).replace(/_L/g, "")
                 .replace(/_R/g, "").replace(/Control/g, "Ctrl")
}

// "<Control><Alt>T" to ["Ctrl", "Alt", "T"], like ShortcutItem::setShortcut().
function keyList(accels) {
    return clean(accels, "-").split("-").map(key => displayKeys[key] || key)
}

// "Ctrl+Alt+T", for the conflict tip.
function plusText(accels) {
    return clean(accels, "+")
}

// The red "name [keys]" part of a conflict tip.
function conflictName(conflict) {
    return "<span style=\"color: rgba(255, 90, 90, 1);\">%1 [%2]</span>"
        .arg(conflict.name).arg(plusText(conflict.accels))
}
