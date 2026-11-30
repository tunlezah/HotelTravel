# extract.py OLD_HEADER NEW_HEADER OUT: pull the page-count code out of the real NomadUsage.h
# files (1.0.x and the new one) into a header the harness compiles, so the test runs the
# firmware's own lines, not a copy that could drift.
import re, sys
old, new, out = (open(sys.argv[1]).read(), open(sys.argv[2]).read(), sys.argv[3])
def grab(src, start, end, what):
    i = src.find(start); j = src.find(end, i)
    if i < 0 or j < 0: sys.exit("extract: can't find %s" % what)
    return src[i:j]
o = []
# new: the frozen v1 order and the name lookup
o.append(grab(new, "static const char *const kUsagePagesV1", "static volatile bool g_useDirty", "kUsagePagesV1"))
# new: loader's page block, wrapped in a function
blk = grab(new, '      if (d["pages"].is<JsonObject>())', "      JsonArray top = d[\"top\"];", "new loader")
o.append("static void newLoad(JsonDocument &d) {\n" + blk + "}\n")
# new: writer's page lines (file form)
w = grab(new, '    JsonObject pg = d["pages"].to<JsonObject>();', "  } else {", "new writer")
o.append("static void newSave(JsonDocument &d, const UsageCounts &before, const UsageCounts &now) {\n  d[\"v\"] = 2;\n" + w + "}\n")
# old 1.0.x: loader and writer page lines
ol = grab(old, '      JsonArray pg = d["pages"];', "      JsonArray top = d[\"top\"];", "old loader")
o.append("static void oldLoad(JsonDocument &d) {\n" + ol.replace("g_useBefore", "g_oldBefore").replace("USAGE_PAGES", "OLD_PAGES") + "}\n")
ow = grab(old, '    JsonArray pg = d["pages"].to<JsonArray>();', "  } else {", "old writer")
o.append("static void oldSave(JsonDocument &d, const OldCounts &before, const OldCounts &now) {\n  d[\"v\"] = 1;\n" + ow.replace("USAGE_PAGES", "OLD_PAGES") + "}\n")
open(out, "w").write("\n".join(o))
