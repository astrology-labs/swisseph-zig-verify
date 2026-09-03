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

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    const dates = [_]f64{ 2415020.0, 2415220.0, 2419020.0, 2433000.5, 2437000.5, 2444239.4, 2444239.5, 2444239.6, 2451544.4, 2451544.5, 2451544.6, 2451545.0, 2455000.5, 2469000.5, 2475000.5 };
    const bodies = [_]i32{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 10000 + 1566 };
    const flags = [_]i32{ 4, 2, 4 | 16, 2 | 16, 2 | 256, 2 | 64, 2 | 32, 4 | 32 };

    for (dates) |d| {
        for (bodies) |b| {
            for (flags) |f| {
                var serr: [256]u8 = [_]u8{0} ** 256;
                var attr: [20]f64 = [_]f64{0} ** 20;
                const retflag = swecl.swe_pheno(d, b, f, &attr, &serr, &swed, models, &dctx);
                _ = printf("p %d %.17g %d -> %d", b, d, f, retflag);
                for (attr[0..6]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else if (c == '\\') _ = printf("\\\\") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    const duts = [_]f64{ 2415020.0, 2444239.5, 2451544.5, 2451545.0, 2469000.5 };
    for (duts) |d| {
        for (bodies) |b| {
            for (flags[0..4]) |f| {
                var serr: [256]u8 = [_]u8{0} ** 256;
                var attr: [20]f64 = [_]f64{0} ** 20;
                const retflag = swecl.swe_pheno_ut(d, b, f, &attr, &serr, &swed, models, &dctx);
                _ = printf("q %d %.17g %d -> %d", b, d, f, retflag);
                for (attr[0..6]) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(" serr='");
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') _ = printf("\\n") else if (c == '\\') _ = printf("\\\\") else _ = printf("%c", @as(c_int, c));
                }
                _ = printf("'\n");
            }
        }
    }

    const sites = [_][3]f64{ .{ 13.5, 52.5, 40 }, .{ -74.0, 40.7, 10 }, .{ 0, 65, 0 } };
    const topoflags = [_]i32{ 2 | 32768, 4 | 32768, 2 | 32768 | 256, 2 | 32768 | 16 };
    for (sites) |site| {
        _ = printf("w %.17g %.17g %.17g\n", site[0], site[1], site[2]);
        sweph.swe_set_topo(site[0], site[1], site[2], &swed);
        for (duts) |d| {
            for (bodies[0..3]) |b| {
                for (topoflags) |f| {
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var attr: [20]f64 = [_]f64{0} ** 20;
                    const retflag = swecl.swe_pheno(d, b, f, &attr, &serr, &swed, models, &dctx);
                    _ = printf("p %d %.17g %d -> %d", b, d, f, retflag);
                    for (attr[0..6]) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else if (c == '\\') _ = printf("\\\\") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                    var serr2: [256]u8 = [_]u8{0} ** 256;
                    var attr2: [20]f64 = [_]f64{0} ** 20;
                    const retflag2 = swecl.swe_pheno_ut(d, b, f, &attr2, &serr2, &swed, models, &dctx);
                    _ = printf("q %d %.17g %d -> %d", b, d, f, retflag2);
                    for (attr2[0..6]) |v| _ = printf(" %.17g", v);
                    const serr_len2 = std.mem.indexOfScalar(u8, &serr2, 0) orelse 0;
                    _ = printf(" serr='");
                    for (serr2[0..serr_len2]) |c| {
                        if (c == '\n') _ = printf("\\n") else if (c == '\\') _ = printf("\\\\") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }
}
