const std = @import("std");
const sweph = @import("../sweph.zig");
const swecl = @import("../swecl.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

fn runCase(is_truehor: bool, tjd_ut: f64, ipl: i32, star: []const u8, epheflag: i32, rsmi: i32, geopos: [3]f64, atpress: f64, attemp: f64, horhgt: f64, swed: *sweph.Swed, models: lib.AstroModels, dctx: *deltat.DeltatCtx, cctx: *swecl.SweclCtx) void {
    var serr: [256]u8 = [_]u8{0} ** 256;
    var tret: f64 = 0;
    var star_buf: [256]u8 = [_]u8{0} ** 256;
    const star_opt: ?[]u8 = if (std.mem.eql(u8, star, "-")) null else blk: {
        @memcpy(star_buf[0..star.len], star);
        star_buf[star.len] = 0;
        break :blk star_buf[0..star.len];
    };
    const retc = if (is_truehor)
        swecl.swe_rise_trans_true_hor(tjd_ut, ipl, star_opt, epheflag, rsmi, &geopos, atpress, attemp, horhgt, &tret, &serr, swed, models, dctx, cctx)
    else
        swecl.swe_rise_trans(tjd_ut, ipl, star_opt, epheflag, rsmi, &geopos, atpress, attemp, &tret, &serr, swed, models, dctx, cctx);
    _ = printf("%c %d %.17g %d %d '%s' %.17g %.17g %.17g %.17g %.17g", if (is_truehor) @as(c_int, 'k') else @as(c_int, 'i'), ipl, tjd_ut, epheflag, rsmi, star.ptr, geopos[0], geopos[1], geopos[2], atpress, attemp);
    if (is_truehor) _ = printf(" %.17g", horhgt);
    _ = printf(" -> %d", retc);
    _ = printf(" %.17g", tret);
    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
    _ = printf(" serr='");
    for (serr[0..serr_len]) |c| {
        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
    }
    _ = printf("'\n");
}

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};
    var cctx = swecl.SweclCtx{};

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    const sites = [_][3]f64{
        .{ 13.5, 52.5, 40 }, .{ -74.0, 40.7, 10 },  .{ 0, 70, 0 },
        .{ 0, 0, 0 },        .{ 180, -33.9, 1200 }, .{ -100, 65, 300 },
    };
    const duts = [_]f64{ 2451544.5, 2451560.5, 2451590.5, 2451620.5, 2461000.5, 2415020.0 };
    const bodies = [_]i32{ 0, 1, 2, 3, 4, 5, 6, 11 };
    const rsmis = [_]i32{ 1, 2, 1 | 256, 1 | 8192, 4, 8, 1 | 512, 1 | 128, 1 | 256 | 512 | 128, 1 | 16384, 1 | 32768, 2 | 32768 };
    const epheflags = [_]i32{ 2, 4 };

    for (sites) |site| {
        for (duts) |d| {
            for (bodies) |b| {
                for (0..rsmis.len) |ri| {
                    const r = rsmis[ri];
                    const e = if (ri == 0) @as(usize, 1) else @as(usize, 0);
                    const geopos = site;
                    runCase(false, d, b, "-", epheflags[e], r, geopos, 1013.25, 10, 0, &swed, models, &dctx, &cctx);
                }
            }
        }
    }

    const horhgts = [_]f64{ 0, 5, -100 };
    for (sites) |site| {
        for (duts) |d| {
            for (bodies[0..4]) |b| {
                for (rsmis) |r| {
                    for (horhgts) |hh| {
                        const geopos = site;
                        runCase(true, d, b, "-", 2, r, geopos, 0, 10, hh, &swed, models, &dctx, &cctx);
                    }
                }
            }
        }
    }

    const twis = [_]i32{ 2 | 1024, 1 | 2048, 1 | 4096 };
    for (sites) |site| {
        for (duts) |d| {
            for (twis) |r| {
                const geopos = site;
                runCase(false, d, 0, "-", 2, r, geopos, 1013.25, 10, 0, &swed, models, &dctx, &cctx);
            }
        }
    }

    const starnames = [_][]const u8{ "Sirius", "Aldebaran", "Regulus", "AlderaanX", "svarog,%s" };
    for (0..4) |si| {
        const site = sites[si];
        const star = starnames[si];
        for (duts) |d| {
            for (rsmis[0..6]) |r| {
                runCase(false, d, 0, star, 2, r, site, 1013.25, 10, 0, &swed, models, &dctx, &cctx);
            }
        }
    }

    {
        var geopos: [3]f64 = .{ 13.5, 52.5, 30000 };
        runCase(false, 2451544.5, 0, "-", 2, 1, geopos, 1013.25, 10, 0, &swed, models, &dctx, &cctx);
        geopos[2] = -600;
        runCase(false, 2451544.5, 0, "-", 2, 1, geopos, 1013.25, 10, 0, &swed, models, &dctx, &cctx);
    }
}
