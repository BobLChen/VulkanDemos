"""Rebuild the Vulkan 1.2.176 -> 1.4.372 comparison and live query table.

Inputs are the original Khronos Vulkan-Docs vk.xml files. Nothing is downloaded
by this program. Keep the SHA-256 values and the Chinese annotations in sync with
the registry versions when updating the snapshot.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
SAMPLE = ROOT / "examples/105_FeatureAtlas"
CATEGORIES = {
    "R": "光栅与附件", "S": "着色语言", "P": "管线与提交", "M": "资源与内存",
    "A": "光线追踪", "C": "计算与矩阵", "V": "视频", "W": "显示与呈现",
    "D": "调试与查询", "X": "平台互操作",
}
DIGESTS = {
    "1.2.176": "05e73d2cb555dec31e1b51af34b04d8da2726975f7722665a0a8c9fab4c97b99",
    "1.4.372": "ec7694a94dfec1d95a09b36b1c8e158d965768b6770b632be89bb3d9b8b7aff3",
}


def load(path, version):
    blob = path.read_bytes()
    if hashlib.sha256(blob).hexdigest() != DIGESTS[version]:
        raise SystemExit(f"Expected the original v{version}/xml/vk.xml in {path}")
    root = ET.fromstring(blob)
    return root, {e.get("name"): e for e in root.findall("./extensions/extension")
                  if "vulkan" in e.get("supported", "").split(",") and e.get("name", "").startswith("VK_")}


def commands(ext):
    return {c.get("name") for c in ext.findall("./require/command")}


def features(ext, structs, enums):
    # Prefer the extension's own spellings, since the mobile NDK may predate promotion.
    for group in ext.findall("./require"):
        if group.get("depends") or group.get("api", "vulkan") != "vulkan":
            continue
        for ref in group.findall("type"):
            name = ref.get("name")
            if not name.startswith("VkPhysicalDevice") or "Features" not in name:
                continue
            spec = structs[name]
            while spec.get("alias"):
                spec = structs[spec.get("alias")]
            if "VkPhysicalDeviceFeatures2" not in spec.get("structextends", "").split(","):
                continue
            fields = [m.findtext("name") for m in spec.findall("member") if m.findtext("type") == "VkBool32"]
            token = enums.get("VKSTRUCTURETYPE" + name[2:].upper(), spec.find("member").get("values"))
            if fields:
                yield name, token, fields


def build(old_path, new_path):
    _, old = load(old_path, "1.2.176")
    xml, new = load(new_path, "1.4.372")
    structs = {t.get("name"): t for t in xml.findall("./types/type") if t.get("name")}
    enums = {t.get("name").replace("_", ""): t.get("name") for t in xml.iter("enum")
             if t.get("name", "").startswith("VK_STRUCTURE_TYPE_")}
    added = new.keys() - old.keys()
    updated = {k for k in new.keys() & old.keys() if commands(new[k]) - commands(old[k])}
    promoted = {k for k in new if new[k].get("promotedto") in ("VK_VERSION_1_3", "VK_VERSION_1_4")}
    keys = sorted(added | updated | promoted)
    with (SAMPLE / "topics.tsv").open(encoding="utf-8") as source:
        rows = list(csv.DictReader(source, delimiter="\t"))
    if [r["extension"] for r in rows] != keys:
        raise ValueError("topics.tsv must contain each compared extension exactly once in registry name order")
    lessons = {p.parent.name.split("_")[0]: p.parent.name for p in (ROOT / "examples").glob("[0-9]*_*/Demo.cpp")}
    cases, entries, results = [], [], []
    for idx, row in enumerate(rows):
        key, cat = row["extension"], row["category"]
        if row["demos"] == "-":
            row["demos"] = ""
        ext = new[key]
        core = ext.get("promotedto", "")
        ver = int(core[-1]) if key in promoted else 0
        kind = "新增" if key in added else "新增命令" if key in updated else "旧扩展入核"
        names = sorted(commands(ext) - (commands(old[key]) if key in updated else set()))
        caps = list(features(ext, structs, enums))
        fields = [flag for _, _, flags in caps for flag in flags]
        if len(fields) > 64:
            raise ValueError(key)
        if caps:
            cases.extend([f"#if defined({key})", f"case {idx}:"])
            for name, token, flags in caps:
                pointers = ", ".join(f"&{name}::{x}" for x in flags)
                cases.append(f"    Read<{name}>(state, {token}, {{{pointers}}});")
            cases.extend(["    break;", "#endif"])
        demos = row["demos"].split(",") if row["demos"] else []
        links = " ".join(f"[{n}](../examples/{lessons[n]}/README.md)" for n in demos)
        fields_text = ", ".join(fields)
        role = "instance" if ext.get("type") == "instance" else "device"
        vals = [key, cat, role, ext.get("platform", ""), ", ".join(names), fields_text, row["demos"],
                ext.get("depends", "")]
        entries.append("    {" + ", ".join(json.dumps(x) for x in vals) + f", {ver}" + "},")
        results.append(dict(index=idx+1, name=key, category=CATEGORIES[cat], description=row["purpose"],
                            status=kind, core=f"1.{ver}" if ver else "", successor=core if not ver else "",
                            scope=role, platform=ext.get("platform", ""), number=int(ext.get("number")),
                            depends=ext.get("depends", ""), bits=fields, api=names, demos=demos, links=links))
    data = "// Generated by tools/vulkan_inventory.py from Khronos vk.xml. See topics.tsv.\n"
    data += "#ifdef ATLAS_QUERY\n" + "\n".join(cases) + "\n#else\n" + "\n".join(entries) + "\n#endif\n"
    print(f"{len(old)} -> {len(new)} named Vulkan extensions, {len(added)} added, {len(updated)} gained commands, "
          f"{len(promoted)} promoted, {len(keys)} distinct entries. {len(old.keys()-new.keys())} old names retired.")
    return results, data


def document(rows):
    notes = """# Vulkan 特性逐项对照

工程原有 Windows 头文件为 1.2.176。以 [旧版注册表](https://github.com/KhronosGroup/Vulkan-Docs/blob/v1.2.176/xml/vk.xml) 和 [2026-12-18 发布的 1.4.372 注册表](https://github.com/KhronosGroup/Vulkan-Docs/blob/v1.4.372/xml/vk.xml) 为边界，只统计 supported 包含 vulkan 的扩展。该方法比较 API 基线，不能把头文件修订号当成每个旧示例的写作日期。

旧版 240 个名称，新版 489 个。新增 253 个，退出该集合的 4 个名称为 VK_EXT_video_decode_h264、VK_EXT_video_decode_h265、VK_EXT_video_encode_h264 和 VK_KHR_portability_subset。旧版视频扩展有后来的 KHR 接口，移出统计集合并不代表所有实现都移除了对应功能。

将新增名称、旧扩展新增命令的 6 项、1.3 和 1.4 的 39 项入核记录合并去重，得到以下 279 项。扩展可能是别名、厂商变体、平台接口或仍在试行的提案。核心提升可能只含部分功能，详见 [Khronos 核心版本差异](https://docs.vulkan.org/spec/latest/appendices/versions.html)。仅修订说明、枚举别名以及旧扩展中未增加命令的勘误不单独列为演示。

查看 [示例总览](../examples/common/modern/README.md) 了解运行方式。每行编号对应 [105 号实时查询](../examples/105_FeatureAtlas/README.md) 的 Entry。点击扩展名查规范。功能示例列只链接使用相关 API 或核心等价路径的代码。留空表示此行仅有能力查询，不能据此判断驱动已执行该功能。部分示例侧重资源创建、会话、查询或兼容路径，具体边界见各自说明。功能位栏列出扩展主要特性结构中的布尔位，附加依赖、格式与队列限制仍需按规范检查。

"""
    for group in ["1.3", "1.4", ""]:
        notes += "## " + ("提升至核心 " + group if group else "其他扩展和命令变更") + "\n\n"
        notes += "| 编号 | 扩展与规范 | 对比 | 分类 | 用途 | 功能示例 | 命令或功能位 |\n|---:|---|---|---|---|---|---|\n"
        for r in rows:
            if r["core"] != group:
                continue
            name = r["name"]
            url = f"https://docs.vulkan.org/refpages/latest/refpages/source/{name}.html"
            items = "、".join(f"`{a}`" for a in r["api"] + r["bits"])
            label = r["status"] + (" · " + r["platform"] if r["platform"] else "")
            notes += (f"| {r['index']} | [{name}]({url}) | {label} | {r['category']} | {r['description']} "
                      f"| {r['links']} | {items} |\n")
        notes += "\n"
    return notes.rstrip() + "\n"


def dependencies(expression):
    """Convert vk.xml's comma (OR) and plus (AND) groups to a safe data tree."""
    if not expression:
        return []
    tokens = re.findall(r"VK_\w+|[(),+]", expression)
    if "".join(tokens) != expression:
        raise ValueError(expression)
    index = 0

    def group():
        nonlocal index
        items, op = [], ""
        while index < len(tokens):
            token = tokens[index]
            index += 1
            if token == "(":
                items.append(group())
            elif token == ")":
                break
            elif token in (",", "+"):
                if op and op != token:
                    raise ValueError(f"Ambiguous dependency group in {expression}")
                op = token
            else:
                items.append(token)
        return [op, *items] if op else items[0]

    tree = group()
    if index != len(tokens):
        raise ValueError(expression)
    return tree


def load_log(path, rows):
    log = path.read_text(encoding="utf-8", errors="replace")
    gpu = re.search(r"^.*?device=([^\r\n]+)", log, re.M)
    api = re.search(r"\[Modern\] feature=Vulkan 1\.2\.176 to 1\.4\.372 api=1\.(\d+)", log)
    lines = re.findall(r"^CAP (\d+) (\d+) (\d+) (\d+) (\d+)$", log, re.M)
    if not gpu or not api or len(lines) != len(rows):
        raise ValueError(f"Expected one complete 105_FeatureAtlas log for this registry in {path}")
    values = []
    for r, line in zip(rows, lines):
        number, listed, core, tested, mask = map(int, line)
        if (number != r["index"] or tested not in (0, len(r["bits"])) or mask >> tested or
                core not in (0, 1) or listed > 0xffffffff):
            raise ValueError(f"Unexpected CAP record {number} in {path}")
        values.append([listed, core, tested, str(mask)])
    return {"name": gpu[1][:128], "minor": int(api[1]), "values": values}


def lab(rows, registry, logs):
    _, extensions = load(registry, "1.4.372")
    experiments = []
    for item in rows:
        ext = extensions[item["name"]]
        names = [t.get("name") for t in ext.findall("./require/type")]
        blocks = list(dict.fromkeys(n for n in names if n.startswith("Vk")))
        tokens = [t.get("name") for t in ext.findall("./require/enum") if t.get("extends")]
        experiments.append(dict(item, tree=dependencies(item["depends"]), structs=blocks, tokens=tokens))
    data = {"rows": experiments, "devices": [load_log(path, rows) for path in logs]}
    # The embedded JSON must never close its script element, even with a custom device name.
    payload = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace("<", "\\u003c")
    template = (SAMPLE / "Explore.html.in").read_text(encoding="utf-8")
    return template.replace("%%DATA%%", payload)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("registry", type=Path)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--html", type=Path, help="Write an offline dependency lab using the registry")
    parser.add_argument("--log", type=Path, action="append", default=[], help="105_FeatureAtlas.log to compare")
    args = parser.parse_args()
    if args.log and not args.html:
        parser.error("--log requires --html")
    rows, data = build(args.baseline, args.registry)
    for path, value in [(SAMPLE / "Registry.inc", data), (ROOT / "document/VULKAN_FEATURES.md", document(rows))]:
        if args.check:
            if value != path.read_text(encoding="utf-8"):
                raise SystemExit(f"Stale snapshot: {path}")
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("w", encoding="utf-8", newline="\n") as f:
                f.write(value)

    if args.html:
        content = lab(rows, args.registry, args.log)
        with args.html.open("x", encoding="utf-8", newline="\n") as f:
            f.write(content)


if __name__ == "__main__":
    main()
