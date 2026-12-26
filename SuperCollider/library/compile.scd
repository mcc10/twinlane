// Loads every file, keeps the SynthDefs that need only the standard UGens, writes them compiled with their controls.
(
var dir = "/home/claude/lib/out/".standardizePath, src = "/home/claude/lib/src".standardizePath, core = Set.new, bad = List.new, list = List.new, extra;
~dirt = (numChannels: 2);
("mkdir -p " ++ dir).systemCmd;
PathName(src).folders.do { |bank|
	bank.files.do { |f|
		var before = SynthDescLib.global.synthDescs.keys.copy, code, res;
		code = File.readAllString(f.fullPath);
		res = try { code.compile !? { |x| x.value } } { |e| ("BAD " ++ f.fileName ++ " " ++ e.errorString).postln; nil };
		if(res.isNil) { ("NIL " ++ bank.folderName ++ "/" ++ f.fileName).postln };
		SynthDescLib.global.synthDescs.keys.difference(before).do { |k| try {
			var d = SynthDescLib.global.at(k);
			("DEF|" ++ bank.folderName ++ "|" ++ f.fileName ++ "|" ++ k ++ "|" ++ d.hasGate ++ "|" ++ (d.metadata !? { |m| m[\credit].asString.replace("\n", " ").replace("|", "/") } ? "") ++ "|" ++ d.controls.collect { |c| c.name.asString ++ "=" ++ c.defaultValue.asString }.join(";")).postln;
			File(dir +/+ k ++ ".scsyndef", "wb").write(d.def.asBytes).close } { |e| ("BADW " ++ k ++ " " ++ e.errorString).postln };
		};
	};
};
0.exit;
)
