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

    const dates = [_]f64{ 2451544.5, 2451545.0, 2433000.5, 2469000.5, 2415020.0 };
    const bodies = [_]i32{ 0, 1, 2, 3, 4, 14, 5, 6, 7, 8, 9, 15 };
    const methods = [_]i32{ 0, 1, 2, 4, 4 | 256, 2 | 256 };
    const flags = [_]i32{ 2, 4, 2 | 256, 4 | 256, 2 | 8, 2 | 64, 2 | 32, 2 | 8192, 2 | 4096, 2 | 256 | 64 | 16 };

    for (0..dates.len) |d| {
        for (0..bodies.len) |b| {
            for (0..methods.len) |m| {
                for (0..flags.len) |f| {
                    if ((d + b + m + f) % 3 != 0) continue;
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var xnasc: [6]f64 = [_]f64{0} ** 6;
                    var xndsc: [6]f64 = [_]f64{0} ** 6;
                    var xperi: [6]f64 = [_]f64{0} ** 6;
                    var xaphe: [6]f64 = [_]f64{0} ** 6;
                    const retval = swecl.swe_nod_aps(dates[d], bodies[b], flags[f], methods[m], &xnasc, &xndsc, &xperi, &xaphe, &serr, &swed, models, &dctx);
                    _ = printf("n1 %d %.17g %d %d -> %d", bodies[b], dates[d], flags[f], methods[m], retval);
                    for (xnasc) |v| _ = printf(" %.17g", v);
                    for (xndsc) |v| _ = printf(" %.17g", v);
                    for (xperi) |v| _ = printf(" %.17g", v);
                    for (xaphe) |v| _ = printf(" %.17g", v);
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

    for (0..dates.len) |d| {
        for (0..bodies.len) |b| {
            for (0..methods.len) |m| {
                for (0..flags.len) |f| {
                    if ((d + b + m + f) % 5 != 0) continue;
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var xnasc: [6]f64 = [_]f64{0} ** 6;
                    var xndsc: [6]f64 = [_]f64{0} ** 6;
                    var xperi: [6]f64 = [_]f64{0} ** 6;
                    var xaphe: [6]f64 = [_]f64{0} ** 6;
                    const retval = swecl.swe_nod_aps_ut(dates[d], bodies[b], flags[f], methods[m], &xnasc, &xndsc, &xperi, &xaphe, &serr, &swed, models, &dctx);
                    _ = printf("n2 %d %.17g %d %d -> %d", bodies[b], dates[d], flags[f], methods[m], retval);
                    for (xnasc) |v| _ = printf(" %.17g", v);
                    for (xndsc) |v| _ = printf(" %.17g", v);
                    for (xperi) |v| _ = printf(" %.17g", v);
                    for (xaphe) |v| _ = printf(" %.17g", v);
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
        const bad = [_]i32{ 10, 11, 12, 13, 22, 23, -5 };
        for (bad) |bad_ipl| {
            var serr: [256]u8 = [_]u8{0} ** 256;
            var xnasc: [6]f64 = [_]f64{0} ** 6;
            var xndsc: [6]f64 = [_]f64{0} ** 6;
            var xperi: [6]f64 = [_]f64{0} ** 6;
            var xaphe: [6]f64 = [_]f64{0} ** 6;
            const retval = swecl.swe_nod_aps(2451544.5, bad_ipl, 2, 0, &xnasc, &xndsc, &xperi, &xaphe, &serr, &swed, models, &dctx);
            _ = printf("n1 %d %.17g %d %d -> %d", bad_ipl, @as(f64, 2451544.5), @as(c_int, 2), @as(c_int, 0), retval);
            for (xnasc) |v| _ = printf(" %.17g", v);
            for (xndsc) |v| _ = printf(" %.17g", v);
            for (xperi) |v| _ = printf(" %.17g", v);
            for (xaphe) |v| _ = printf(" %.17g", v);
            const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
            _ = printf(" serr='");
            for (serr[0..serr_len]) |c| {
                if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
            }
            _ = printf("'\n");
        }
    }

    const eflags = [_]i32{ 2, 4, 2 | 8, 2 | (1 << 17), 4 | (1 << 17) };
    for (dates) |d| {
        for (bodies) |b| {
            for (eflags) |f| {
                var serr: [256]u8 = [_]u8{0} ** 256;
                var dret: [50]f64 = [_]f64{0} ** 50;
                const retval = swecl.swe_get_orbital_elements(d, b, f, &dret, &serr, &swed, models, &dctx);
                _ = printf("o1 %d %.17g %d -> %d", b, d, f, retval);
                for (dret[0..17]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    const tflags = [_]i32{ 2, 4, 2 | 8, 2 | 16 * 1024 };
    for (dates) |d| {
        for (bodies) |b| {
            for (tflags) |f| {
                var serr: [256]u8 = [_]u8{0} ** 256;
                var dmax: f64 = 0;
                var dmin: f64 = 0;
                var dtrue: f64 = 0;
                const retval = swecl.swe_orbit_max_min_true_distance(d, b, f, &dmax, &dmin, &dtrue, &serr, &swed, models, &dctx);
                _ = printf("o2 %d %.17g %d -> %d", b, d, f, retval);
                _ = printf(" %.17g", dmax);
                _ = printf(" %.17g", dmin);
                _ = printf(" %.17g", dtrue);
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
        const sites = [_][3]f64{ .{ 13.5, 52.5, 40 }, .{ -74.0, 40.7, 10 }, .{ 0, 65, 0 } };
        const stars = [_][]const u8{ "-", "Sirius", "Aldebaran" };
        const gs = [_]i32{ 0, 1, 2, 4, 5, 9 };
        var geopos: [3]f64 = undefined;
        for (0..sites.len) |s| {
            for (dates) |d| {
                for (0..4) |m2| {
                    for (gs) |g| {
                        geopos[0] = sites[s][0];
                        geopos[1] = sites[s][1];
                        geopos[2] = sites[s][2];
                        var serr: [256]u8 = [_]u8{0} ** 256;
                        var dgsect: f64 = 0;
                        const retval = swecl.swe_gauquelin_sector(d, g, null, 2, @intCast(m2), &geopos, 1013.25, 10, &dgsect, &serr, &swed, models, &dctx, &cctx);
                        _ = printf("g1 %d %.17g '%s' %d %d %.17g %.17g -> %d", g, d, stars[0].ptr, @as(c_int, 2), @as(c_int, @intCast(m2)), geopos[0], geopos[1], retval);
                        _ = printf(" %.17g", dgsect);
                        const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                        _ = printf(" serr='");
                        for (serr[0..serr_len]) |c| {
                            if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                        }
                        _ = printf("'\n");
                    }
                    for (1..3) |f2| {
                        geopos[0] = sites[s][0];
                        geopos[1] = sites[s][1];
                        geopos[2] = sites[s][2];
                        var serr: [256]u8 = [_]u8{0} ** 256;
                        var star_buf: [256]u8 = [_]u8{0} ** 256;
                        @memcpy(star_buf[0..stars[f2].len], stars[f2]);
                        star_buf[stars[f2].len] = 0;
                        var dgsect: f64 = 0;
                        const retval = swecl.swe_gauquelin_sector(d, 0, star_buf[0..stars[f2].len], 2, @intCast(m2), &geopos, 1013.25, 10, &dgsect, &serr, &swed, models, &dctx, &cctx);
                        _ = printf("g1 %d %.17g '%s' %d %d %.17g %.17g -> %d", @as(c_int, 0), d, stars[f2].ptr, @as(c_int, 2), @as(c_int, @intCast(m2)), geopos[0], geopos[1], retval);
                        _ = printf(" %.17g", dgsect);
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
        _ = printf("tp %.17g %.17g %.17g\n", sites[0][0], sites[0][1], sites[0][2]);
        sweph.swe_set_topo(sites[0][0], sites[0][1], sites[0][2], &swed);
        var geopos2: [3]f64 = .{ sites[0][0], sites[0][1], sites[0][2] };
        for (dates) |d| {
            for (gs[0..4]) |g| {
                for (0..2) |m2| {
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var dgsect: f64 = 0;
                    const retval = swecl.swe_gauquelin_sector(d, g, null, 2 | 32768, @intCast(m2), &geopos2, 1013.25, 10, &dgsect, &serr, &swed, models, &dctx, &cctx);
                    _ = printf("g1 %d %.17g '%s' %d %d %.17g %.17g -> %d", g, d, stars[0].ptr, @as(c_int, 2 | 32768), @as(c_int, @intCast(m2)), geopos2[0], geopos2[1], retval);
                    _ = printf(" %.17g", dgsect);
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
