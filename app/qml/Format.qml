pragma Singleton
import QtQuick

// Arabic number/word helpers and search normalisation.
QtObject {
    function arabicDigits(v) {
        return String(v).replace(/[0-9]/g, function (d) { return "٠١٢٣٤٥٦٧٨٩"[d] })
    }
    function westernDigits(s) {
        return String(s).replace(/[٠-٩]/g, function (d) { return "٠١٢٣٤٥٦٧٨٩".indexOf(d) })
    }
    function countWord(n, one, two, few, many) {
        if (n === 1) return one
        if (n === 2) return two
        var r = n % 100
        return n + (r >= 3 && r <= 10 ? few : many)
    }
    function ayatText(n) { return countWord(n, "آية واحدة", "آيتان", " آيات", " آية") }
    function dailyGoalText(unit, n) {
        if (unit === "page")
            return countWord(n, "صفحة واحدة", "صفحتان", " صفحات", " صفحة")
        if (unit === "hizb")
            return countWord(n, "حزب واحد", "حزبان", " أحزاب", " حزباً")
        return ayatText(n)
    }
    function daysText(n) {
        return n === 0 ? "0 يوم" : countWord(n, "يوم واحد", "يومان", " أيام", " يوماً")
    }
    function streakWord(n) {
        return n >= 3 && n <= 10 ? "أيام متتالية" : n > 10 ? "يوماً متتالياً" : "يوم متتالٍ"
    }
    function percent(read, count) {
        if (count <= 0) return "0%"
        var p = Math.floor(read / count * 100)
        return (read > 0 && p === 0 ? "<1" : p) + "%"
    }
    // Drops diacritics/tatweel, unifies alef/hamza/ya/ta-marbuta forms.
    function normalize(s) {
        return westernDigits(s)
            .replace(/[\u0640\u064B-\u065F\u0670\u06D6-\u06ED]/g, "")
            .replace(/[أإآٱ]/g, "ا")
            .replace(/ؤ/g, "و").replace(/ئ/g, "ي")
            .replace(/ة/g, "ه").replace(/ى/g, "ي")
            .replace(/^\s*سوره\s+/, "")
            .trim()
    }
}
