const std = @import("std");
const sweph = @import("../sweph.zig");
const swecl = @import("../swecl.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};
    var cctx = swecl.SweclCtx{};

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    const sites = [_][3]f64{
        .{ 13.5, 52.5, 40 },
        .{ -74.0, 40.7, 10 },
        .{ 100, -5, 50 },
        .{ 0, 70, 0 },
    };

    {
        const duts = [_]f64{ 2451550.3, 2451626.6, 2451970.5, 2452340.5, 2452765.5, 2453150.5, 2453528.5, 2453900.5, 2454310.5, 2454700.5, 2455055.5, 2455425.5, 2455800.5, 2456200.5, 2456570.5, 2456950.5, 2457360.5, 2457700.5, 2458090.5, 2458470.5, 2458855.5, 2459240.5, 2459610.5, 2460010.5, 2460370.5, 2460760.5, 2461100.5, 2461490.5, 2461860.5, 2462260.5 };
        const flags = [_]i32{ 2, 4 };
        for (duts) |d| {
            for (flags) |fl| {
                var serr: [256]u8 = [_]u8{0} ** 256;
                var geopos2: [2]f64 = undefined;
                var attr: [20]f64 = [_]f64{0} ** 20;
                const retval = swecl.swe_sol_eclipse_where(d, fl, &geopos2, &attr, &serr, &swed, models, &dctx, &cctx);
                _ = printf("ew %.17g %d -> %d", d, fl, retval);
                _ = printf(" %.17g", geopos2[0]);
                _ = printf(" %.17g", geopos2[1]);
                for (attr[0..11]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    {
        const duts = [_]f64{ 2451544.5, 2454000.5, 2458000.5, 2462000.5 };
        const bodies = [_]i32{ 3, 4, 5, 2 };
        for (duts) |d| {
            for (bodies) |b| {
                var serr: [256]u8 = [_]u8{0} ** 256;
                var attr: [20]f64 = [_]f64{0} ** 20;
                var geopos2: [2]f64 = undefined;
                const retval = swecl.swe_lun_occult_where(d, b, null, 2, &geopos2, &attr, &serr, &swed, models, &dctx, &cctx);
                _ = printf("ow %.17g %d -> %d", d, b, retval);
                _ = printf(" %.17g", geopos2[0]);
                _ = printf(" %.17g", geopos2[1]);
                for (attr[0..11]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    {
        const duts = [_]f64{ 2457986.6, 2460408.7, 2461228.7, 2461597.7 };
        for (duts) |d| {
            for (sites) |site| {
                for (0..2) |fi| {
                    const fl: i32 = if (fi == 0) 2 else 4;
                    var geopos: [3]f64 = .{ site[0], site[1], site[2] };
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var attr: [20]f64 = [_]f64{0} ** 20;
                    const retval = swecl.swe_sol_eclipse_how(d, fl, &geopos, &attr, &serr, &swed, models, &dctx, &cctx);
                    _ = printf("eh %.17g %d %.17g %.17g %.17g -> %d", d, fl, geopos[0], geopos[1], geopos[2], retval);
                    for (attr[0..11]) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }

    {
        const duts = [_]f64{ 2458504.9, 2459361.3, 2459891.7, 2460749.3, 2460571.8 };
        for (duts) |d| {
            for (0..2) |fi| {
                const fl: i32 = if (fi == 0) 2 else 4;
                for (sites[0..2]) |site| {
                    var geopos: [3]f64 = .{ site[0], site[1], site[2] };
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var attr: [20]f64 = [_]f64{0} ** 20;
                    const retval = swecl.swe_lun_eclipse_how(d, fl, &geopos, &attr, &serr, &swed, models, &dctx, &cctx);
                    _ = printf("lh %.17g %d %.17g %.17g %.17g -> %d", d, fl, geopos[0], geopos[1], geopos[2], retval);
                    for (attr[0..11]) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
                {
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var attr: [20]f64 = [_]f64{0} ** 20;
                    const retval = swecl.swe_lun_eclipse_how(d, fl, null, &attr, &serr, &swed, models, &dctx, &cctx);
                    _ = printf("lh %.17g %d -> %d", d, fl, retval);
                    for (attr[0..11]) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }

    {
        const starts = [_]f64{ 2457980.5, 2460400.5, 2461090.5, 2461580.5, 2461850.5, 2453520.5, 2460300.5 };
        const types = [_]i32{ 0, 4, 8, 16 };
        const backs = [_]i32{ 0, 1 };
        for (starts) |s| {
            for (types) |t| {
                for (backs) |b| {
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var tret: [10]f64 = [_]f64{0} ** 10;
                    const retval = swecl.swe_sol_eclipse_when_glob(s, 2, t, &tret, b != 0, &serr, &swed, models, &dctx, &cctx);
                    _ = printf("eg %.17g %d %d -> %d", s, t, b, retval);
                    for (tret[0..10]) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }

    {
        const starts = [_]f64{ 2458500.5, 2459350.5, 2459880.5, 2460740.5, 2461000.5, 2455100.5 };
        const types = [_]i32{ 0, 4, 64 };
        const c_types = [_]i32{ 0, 4, 64 };
        _ = types;
        for (starts) |s| {
            for (c_types) |t| {
                for (0..2) |b| {
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var tret: [10]f64 = [_]f64{0} ** 10;
                    const retval = swecl.swe_lun_eclipse_when(s, 2, t, &tret, @intCast(b), &serr, &swed, models, &dctx, &cctx);
                    _ = printf("lg %.17g %d %d -> %d", s, t, @as(c_int, @intCast(b)), retval);
                    for (tret[0..10]) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }

    {
        const starts = [_]f64{ 2457980.5, 2460400.5, 2461580.5, 2461850.5 };
        for (starts) |s| {
            for (sites) |site| {
                var geopos: [3]f64 = .{ site[0], site[1], site[2] };
                var serr: [256]u8 = [_]u8{0} ** 256;
                var tret: [10]f64 = [_]f64{0} ** 10;
                var attr: [20]f64 = [_]f64{0} ** 20;
                const retval = swecl.swe_sol_eclipse_when_loc(s, 2, &geopos, &tret, &attr, false, &serr, &swed, models, &dctx, &cctx);
                _ = printf("el %.17g %d %.17g %.17g %.17g 0 -> %d", s, @as(c_int, 2), geopos[0], geopos[1], geopos[2], retval);
                for (tret[0..10]) |v| _ = printf(" %.17g", v);
                for (attr[0..11]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    {
        const starts = [_]f64{ 2458500.5, 2459880.5, 2460740.5 };
        for (starts) |s| {
            for (sites) |site| {
                var geopos: [3]f64 = .{ site[0], site[1], site[2] };
                var serr: [256]u8 = [_]u8{0} ** 256;
                var tret: [10]f64 = [_]f64{0} ** 10;
                var attr: [20]f64 = [_]f64{0} ** 20;
                const retval = swecl.swe_lun_eclipse_when_loc(s, 2, &geopos, &tret, &attr, 0, &serr, &swed, models, &dctx, &cctx);
                _ = printf("ll %.17g %d %.17g %.17g %.17g 0 -> %d", s, @as(c_int, 2), geopos[0], geopos[1], geopos[2], retval);
                for (tret[0..10]) |v| _ = printf(" %.17g", v);
                for (attr[0..11]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    {
        const starts = [_]f64{ 2458790.5, 2451544.5, 2459000.5, 2462000.5 };
        const bodies = [_]i32{ 2, 3, 4, 5 };
        for (starts) |s| {
            for (bodies) |b| {
                var serr: [256]u8 = [_]u8{0} ** 256;
                var tret: [10]f64 = [_]f64{0} ** 10;
                const retval = swecl.swe_lun_occult_when_glob(s, b, null, 2, 0, &tret, 0, &serr, &swed, models, &dctx, &cctx);
                _ = printf("og %.17g %d 0 -> %d", s, b, retval);
                for (tret[0..10]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    {
        const starts = [_]f64{ 2458790.5, 2451544.5 };
        const bodies = [_]i32{ 2, 3 };
        for (starts) |s| {
            for (bodies) |b| {
                for (sites[0..2]) |site| {
                    var geopos: [3]f64 = .{ site[0], site[1], site[2] };
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var tret: [10]f64 = [_]f64{0} ** 10;
                    var attr: [20]f64 = [_]f64{0} ** 20;
                    const retval = swecl.swe_lun_occult_when_loc(s, b, null, 2, &geopos, &tret, &attr, 0, &serr, &swed, models, &dctx, &cctx);
                    _ = printf("ol %.17g %d %.17g %.17g %.17g 0 -> %d", s, b, geopos[0], geopos[1], geopos[2], retval);
                    for (tret[0..10]) |v| _ = printf(" %.17g", v);
                    for (attr[0..11]) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }
}
