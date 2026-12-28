(
var w = "W".getenv, portal = File.readAllString(w +/+ "portal.scd_").interpret;
PathName(w).files.do { |f| if(f.extension == "scd") {
	var func = File.readAllString(f.fullPath).compile;
	if(func.isNil) { ("BAD syntax " ++ f.fileName).postln } {
		try { var d = portal.(func.value); d.name = "tl_patch"; File.use(w +/+ f.fileNameWithoutExtension ++ ".scsyndef", "wb", { |o| o.write(d.asBytes) }) } { |e| ("BAD " ++ f.fileName ++ ": " ++ e.errorString).postln };
	};
} };
File.use(w +/+ "tl_copy.scsyndef_", "wb", { |o| o.write(SynthDef(\tl_copy, { ReplaceOut.ar(0, In.ar(2, 2)) }).asBytes) });
0.exit;
)
