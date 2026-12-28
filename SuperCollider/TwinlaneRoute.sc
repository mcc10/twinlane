// Part of Twinlane: where sounds go that the main terminal plays into a channel. See termGroup in twinlane.scd.
TwinlaneRoute { classvar <>server, <>now, <>groups; }

+ Server {
	defaultGroup {
		var g;
		if(this === TwinlaneRoute.server) {
			g = TwinlaneRoute.now ?? { TwinlaneRoute.groups !? { |all| all[thisThread.clock] } };
			if(g.notNil) { ^g };
		};
		^defaultGroup
	}
}
