.pragma library

// Strong password rule, like validatePassword() in the old pages:
// 7 to 16 chars from at least two of digits, lower, upper and symbols.
function strongEnough(password) {
    if (password.length < 7 || password.length > 16)
        return false
    const groups = ["1234567890", "abcdefghijklmnopqrstuvwxyz",
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "~!@#$%^&*()[]{}\\|/?,.<>"]
    let count = 0
    for (const group of groups) {
        if (password.split("").some(c => group.includes(c)))
            ++count
    }
    return count > 1
}

// Alert for a password, or "" when fine. tr is the page's translate.
function alertFor(password, userName, strongCheck, tr) {
    if (!strongCheck || password === "")
        return ""
    if (password.toLowerCase() === userName.toLowerCase())
        return tr("The password should be different from the username")
    if (!strongEnough(password))
        return tr("The password must contain English letters (case-sensitive), numbers or special symbols (~!@#$%^&*()[]{}\\|/?,.<>)")
    return ""
}
