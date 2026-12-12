// Formatting helpers shared by every view.
//
// All user-visible numbers go through LocalizationManager so the numbering
// system, separators, grouping and language stay independent of the view.
pragma Singleton
import QtQuick
import QtQml

QtObject {
    id: format

    function number(value) {
        return localization.number(value, 0);
    }

    function count(value) {
        return localization.integer(value);
    }

    function percent(value) {
        return localization.percent(value);
    }

    function fileNameFromUrl(url) {
        var text = String(url);
        var slash = Math.max(text.lastIndexOf("/"), text.lastIndexOf("\\"));
        var name = slash >= 0 ? text.substring(slash + 1) : text;
        return decodeURIComponent(name);
    }

    function fileUrl(path) {
        var normalized = String(path).replace(/\\/g, "/");
        if (normalized.indexOf("file://") === 0)
            return normalized;
        if (normalized.charAt(0) !== "/")
            normalized = "/" + normalized;
        return "file://" + encodeURI(normalized).replace(/#/g, "%23").replace(/\?/g, "%3F");
    }

    function todayStamp() {
        var now = new Date();
        var month = ("0" + (now.getMonth() + 1)).slice(-2);
        var day = ("0" + now.getDate()).slice(-2);
        return now.getFullYear() + "-" + month + "-" + day;
    }
}
