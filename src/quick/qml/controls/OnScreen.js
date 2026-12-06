.pragma library

// True when some part of the item is inside every clipping parent and the
// item and its window are shown. A child scrolled out of a Flickable still
// has visible set, so the clip rects have to be checked.
function itemOnScreen(item, window) {
    if (!item || !item.visible || item.width <= 0 || item.height <= 0)
        return false

    if (!window || !window.visible || window.visibility === 3 /* Minimized */)
        return false

    const rect = item.mapToItem(null, 0, 0, item.width, item.height)
    for (let p = item.parent; p; p = p.parent) {
        if (!p.clip)
            continue
        const clip = p.mapToItem(null, 0, 0, p.width, p.height)
        if (rect.x + rect.width <= clip.x || rect.x >= clip.x + clip.width
                || rect.y + rect.height <= clip.y || rect.y >= clip.y + clip.height)
            return false
    }

    return rect.x + rect.width > 0 && rect.y + rect.height > 0
            && rect.x < window.width && rect.y < window.height
}
