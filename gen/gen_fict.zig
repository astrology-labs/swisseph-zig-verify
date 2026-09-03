const std = @import("std");
const sweph = @import("../sweph.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");
const swemplan = @import("../swemplan.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;
extern "c" fn mkdir(path: [*:0]const u8, mode: c_uint) c_int;
extern "c" fn fopen(path: [*:0]const u8, mode: [*:0]const u8) ?*anyopaque;
extern "c" fn fputs(s: [*:0]const u8, stream: ?*anyopaque) c_int;
extern "c" fn fclose(stream: ?*anyopaque) c_int;

fn prSerr(serr: []const u8) void {
    _ = printf(
        " serr='",
    );
    for (serr) |c| {
        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
    }
    _ = printf("'\n");
}

fn writeFixture(name: [*:0]const u8, content: [*:0]const u8) void {
    const fp = fopen(name, "w");
    if (fp == null) return;
    _ = fputs(content, fp);
    _ = fclose(fp);
}

fn emitCalc(ipl: i32, tjd_ut: f64, ifl: i32, swed: *sweph.Swed, models: lib.AstroModels, dctx: *deltat.DeltatCtx) void {
    var xx: [6]f64 = [_]f64{0} ** 6;
    var serr: [256]u8 = [_]u8{0} ** 256;
    const retflag = sweph.swe_calc_ut(tjd_ut, ipl, ifl, &xx, swed, models, dctx, &serr);
    _ = printf("u %d %.17g %d -> %d", ipl, tjd_ut, ifl, retflag);
    for (xx) |v| _ = printf(" %.17g", v);
    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
    prSerr(serr[0..serr_len]);
}

fn emitName(ipl: i32, swed: *sweph.Swed, models: lib.AstroModels, dctx: *deltat.DeltatCtx) void {
    var s: [256]u8 = [_]u8{0} ** 256;
    _ = sweph.swe_get_planet_name(ipl, &s, swed, models, dctx, null);
    const slen = std.mem.indexOfScalar(u8, &s, 0) orelse 0;
    _ = printf("c %d -> '", ipl);
    for (s[0..slen]) |c| {
        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
    }
    _ = printf("'\n");
}

fn emitElems(ipl: i32, tjd: f64, mode: i32, swed: *sweph.Swed) void {
    if (mode == 0) {
        var serr: [256]u8 = [_]u8{0} ** 256;
        const res = swemplan.read_elements_file(ipl, tjd, true, &serr, swed);
        const retc: i32 = if (res == null) -1 else 0;
        _ = printf("d %d %.17g %d -> %d", ipl, tjd, mode, retc);
        if (res != null) {
            const r = res.?;
            _ = printf(" %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %d", r.tjd0, r.tequ, r.mano, r.sema, r.ecce, r.parg, r.node, r.incl, r.fict_ifl);
        }
        const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
        prSerr(serr[0..serr_len]);
    } else {
        const pname = swemplan.swi_get_fict_name(ipl, swed);
        const plen = std.mem.indexOfScalar(u8, &pname, 0) orelse 0;
        _ = printf("d %d %.17g %d -> '", ipl, tjd, mode);
        for (pname[0..plen]) |c| {
            if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
        }
        _ = printf("'\n");
    }
}

fn emitOsc(ipl: i32, tjd: f64, swed: *sweph.Swed, models: lib.AstroModels) void {
    const xearth_c = [_]f64{ -0.2, 0.9, 0.397, 1.1e-5, -2.2e-5, 3.3e-6 };
    const xsun_c = [_]f64{ 0.011, -0.022, 0.005, 1.7e-7, 2.3e-8, -1.9e-8 };
    var xp: [6]f64 = [_]f64{0} ** 6;
    var serr: [256]u8 = [_]u8{0} ** 256;
    const retc = swemplan.swi_osc_el_plan(tjd, &xp, ipl, 11, &xearth_c, &xsun_c, models, swed, &serr);
    _ = printf("s %d %.17g -> %d", ipl, tjd, retc);
    for (xp) |v| _ = printf(" %.17g", v);
    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
    prSerr(serr[0..serr_len]);
}

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};

    const iflags = [_]i32{
        4,
        4 | 256,
        4 | 128,
        4 | 256 | 2048,
        4 | 256 | 4096,
        4 | 8192,
        4 | 32,
        4 | 64,
        4 | 16,
        4 | 1024,
        4 | 512,
        4 | 8,
        4 | 16384,
        4 | 256 | 8,
        4 | 256 | 64 | 32 | 4096 | 2048,
        2,
        2 | 256,
        2 | 256 | 2048,
        2 | 16,
        2 | 8,
        2 | 16384,
    };
    const dates = [_]f64{
        2451545.0, 2415020.0, 2431456.5, 2368547.66, 1856113.380954,
        2200000.5, 2550000.5, 2750000.5, 3000000.5,  500000.5,
    };
    const osc_dates = [_]f64{
        2415020.0, 2451545.0, 2368547.66, 2431456.5, 1856113.380954, 2374696.5,
        2395662.5, 2425977.5, 1900000.0,  2500000.0, 1000000.0,      2780000.0,
    };

    // fixtures
    _ = mkdir("fict_fixtures", 0o755);
    writeFixture("fict_fixtures/seorbel.txt", "# fixture: invalid epoch\njunk, J2000, 10.0, 20.0, 0.1, 0, 0, 0, BadEpoch\n");
    writeFixture("fict_fixtures/bad_equinox.txt", "# fixture: invalid equinox\nJ2000, junque, 10.0, 20.0, 0.1, 0, 0, 0, BadEquinox\n");
    writeFixture("fict_fixtures/bad_sema.txt", "# fixture: semi-axis <= 0\nJ2000, J2000, 10.0, -5, 0.1, 0, 0, 0, NegSema\n");
    writeFixture("fict_fixtures/bad_ecce.txt", "# fixture: eccentricity >= 1\nJ2000, J2000, 10.0, 20.0, 1.5, 0, 0, 0, HyperEcce\n");
    writeFixture("fict_fixtures/bad_ecce2.txt", "# fixture: eccentricity < 0\nJ2000, J2000, 10.0, 20.0, -0.5, 0, 0, 0, NegEcce\n");
    writeFixture("fict_fixtures/short_row.txt", "# fixture: fewer than nine elements\nJ2000, J2000, 10.0, 20.0\n");
    writeFixture("fict_fixtures/geo_row.txt", "# fixture: valid geocentric body with T terms\nJ2000,JDATE, 242.2205555 + 5143.5418158 * T, 0.05280098949, 0.0, 0.0, 0.0, 0.0, FixtureGeo, geo\n");
    writeFixture("fict_fixtures/tterms.txt", "# fixture: T terms in several elements\nJ1900,JDATE, 252.8987988 + 707550.7341 * T, 0.13744, 0.019, 322.212069+1670.056*T, 47.787931-1670.056*T, 7.5, FixtureT\n");
    _ = mkdir("fict_empty", 0o755);

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);
    _ = printf("t ephe ../ephe\n");

    for (dates) |tjd_ut| {
        var i: i32 = 40;
        while (i <= 69) : (i += 1) {
            for (iflags) |fl| emitCalc(i, tjd_ut, fl, &swed, models, &dctx);
        }
    }
    {
        var i: i32 = 70;
        while (i <= 75) : (i += 1) emitCalc(i, 2451545.0, 4, &swed, models, &dctx);
    }
    {
        var i: i32 = 40;
        while (i <= 75) : (i += 1) emitName(i, &swed, models, &dctx);
    }

    {
        const ddates = [_]f64{ 2451545.0, 2415020.0, 2700000.0, 1900000.0 };
        for (ddates) |dd| {
            var ipl: i32 = 0;
            while (ipl <= 35) : (ipl += 1) emitElems(ipl, dd, 0, &swed);
        }
        var ipl: i32 = 0;
        while (ipl <= 35) : (ipl += 1) emitElems(ipl, 0, 1, &swed);
    }

    {
        var i: i32 = 0;
        while (i <= 35) : (i += 1) {
            for (osc_dates) |dd| emitOsc(i, dd, &swed, models);
        }
    }

    sweph.swe_set_sid_mode(8192, 0, 0, &swed, &models);
    _ = printf("t sid %d %.17g %.17g\n", @as(c_int, 8192), @as(f64, 0.0), @as(f64, 0.0));
    {
        var i: i32 = 40;
        while (i <= 54) : (i += 1) emitCalc(i, 2451545.0, 4 | 64 * 1024, &swed, models, &dctx);
    }
    {
        var i: i32 = 40;
        while (i <= 54) : (i += 1) emitCalc(i, 2451545.0, 4 | 64 * 1024 | 256, &swed, models, &dctx);
    }
    sweph.swe_set_sid_mode(1 | 8192, 0, 0, &swed, &models);
    _ = printf("t sid %d %.17g %.17g\n", @as(c_int, 1 | 8192), @as(f64, 0.0), @as(f64, 0.0));
    {
        var i: i32 = 40;
        while (i <= 54) : (i += 1) emitCalc(i, 2451545.0, 2 | 64 * 1024 | 256 | 2048, &swed, models, &dctx);
    }

    sweph.swe_set_topo(13.0408, 52.3186, 40.0, &swed);
    _ = printf("t topo 13.0408 52.3186 40.0\n");
    {
        var i: i32 = 40;
        while (i <= 45) : (i += 1) emitCalc(i, 2451545.0, 2 | 256 | 32 * 1024, &swed, models, &dctx);
    }

    sweph.swe_set_ephe_path("./fict_empty", &swed, &models, &dctx, null);
    _ = printf("t ephe ./fict_empty\n");
    {
        const ddates = [_]f64{ 2451545.0, 2415020.0, 2700000.0 };
        var i: i32 = 40;
        while (i <= 60) : (i += 1) emitCalc(i, 2451545.0, 4, &swed, models, &dctx);
        i = 40;
        while (i <= 60) : (i += 1) emitName(i, &swed, models, &dctx);
        for (ddates) |dd| {
            var ipl: i32 = 0;
            while (ipl <= 20) : (ipl += 1) emitElems(ipl, dd, 0, &swed);
        }
        var ipl: i32 = 0;
        while (ipl <= 20) : (ipl += 1) emitElems(ipl, 0, 1, &swed);
        var ii2: i32 = 0;
        while (ii2 <= 20) : (ii2 += 1) emitOsc(ii2, 2451545.0, &swed, models);
    }

    {
        const fixtures = [_][]const u8{
            "fict_fixtures",
            "fict_fixtures/bad_equinox.txt",
            "fict_fixtures/bad_sema.txt",
            "fict_fixtures/bad_ecce.txt",
            "fict_fixtures/bad_ecce2.txt",
            "fict_fixtures/short_row.txt",
            "fict_fixtures/geo_row.txt",
            "fict_fixtures/tterms.txt",
        };
        for (fixtures) |fixture| {
            sweph.swe_set_ephe_path(fixture, &swed, &models, &dctx, null);
            _ = printf("t ephe %s\n", fixture.ptr);
            var i: i32 = 40;
            while (i <= 41) : (i += 1) emitCalc(i, 2451545.0, 4, &swed, models, &dctx);
            emitName(40, &swed, models, &dctx);
            emitElems(0, 2451545.0, 0, &swed);
            emitElems(0, 0, 1, &swed);
            emitOsc(0, 2451545.0, &swed, models);
            emitOsc(0, 2500000.0, &swed, models);
        }
    }
}
