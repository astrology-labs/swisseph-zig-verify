const std = @import("std");
const sweph = @import("../sweph.zig");
const swecl = @import("../swecl.zig");
const swehel = @import("../swehel.zig");
const lib = @import("../swephlib.zig");
const deltat = @import("../deltat.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

pub fn main() !void {
    var swed = sweph.Swed{};
    var dctx = deltat.DeltatCtx{};
    var models = lib.AstroModels{};
    var cctx = swecl.SweclCtx{};
    var hctx = swehel.SwehelCtx{};

    sweph.swe_set_ephe_path("../ephe", &swed, &models, &dctx, null);

    const sites = [_][3]f64{
        .{ 13.5, 52.5, 40 }, .{ -74.0, 40.7, 10 },  .{ 15, 70, 0 },
        .{ 0, 0, 0 },        .{ 180, -33.9, 1200 },
    };
    const atms = [_][4]f64{
        .{ 0, 0, 0, 0 },
        .{ 1013.25, 15, 40, 0 },
        .{ 1013.25, 25, 80, 0 },
        .{ 980, 5, 20, 0 },
        .{ 1013.25, 15, 40, 40 },
    };
    const obss = [_][6]f64{
        .{ 0, 0, 0, 0, 0, 0 },
        .{ 23, 1, 0, 0, 0, 0 },
        .{ 65, 0.8, 0, 0, 0, 0 },
        .{ 30, 1.2, 1, 1, 50, 0.8 },
    };
    const names = [_][]const u8{ "Venus", "MERCURY", "Mars", "Jupiter", "Sirius", "moon", "Saturn", "Aldebaran" };
    const helflags = [_]i32{ 2, 2 | 256, 4, 2 | 16384, 2 | 32768, 2 | 4096, 2 | 8192, 2 | 512, 2 | 65536, 2 | 131072, 2 | 262144, 2 | 524288 };
    const duts = [_]f64{ 2451544.5, 2451600.5, 2461000.5, 2415020.0 };

    for (0..sites.len) |s| {
        for (0..duts.len) |d| {
            for (0..names.len) |n| {
                for (0..helflags.len) |f| {
                    const a = (d + n + f) % 5;
                    const o = (s + n + f) % 4;
                    var dgeo: [3]f64 = .{ sites[s][0], sites[s][1], sites[s][2] };
                    var datm: [4]f64 = .{ atms[a][0], atms[a][1], atms[a][2], atms[a][3] };
                    var dobs: [6]f64 = .{ obss[o][0], obss[o][1], obss[o][2], obss[o][3], obss[o][4], obss[o][5] };
                    var scri: [256]u8 = [_]u8{0} ** 256;
                    // name buffer mutable copy
                    var name_buf: [256]u8 = [_]u8{0} ** 256;
                    @memcpy(name_buf[0..names[n].len], names[n]);
                    name_buf[names[n].len] = 0;
                    const nlen = names[n].len;
                    var dret: [8]f64 = [_]f64{0} ** 8;
                    const retval = swehel.swe_vis_limit_mag(duts[d], &dgeo, &datm, &dobs, name_buf[0..nlen], helflags[f], &dret, &scri, &swed, models, &dctx, &cctx, &hctx);
                    _ = printf("g %.17g %d %d %d %d '%s' -> %d", duts[d], @as(c_int, @intCast(s)), @as(c_int, @intCast(a)), @as(c_int, @intCast(o)), helflags[f], names[n].ptr, retval);
                    for (dret) |v| _ = printf(" %.17g", v);
                    const serr_len = std.mem.indexOfScalar(u8, &scri, 0) orelse 0;
                    _ = printf(" serr='");
                    for (scri[0..serr_len]) |c| {
                        if (c == '\n') _ = printf("\\n") else _ = printf("%c", @as(c_int, c));
                    }
                    _ = printf("'\n");
                }
            }
        }
    }

    const mags = [_]f64{ -1.5, 0.5, 2.0 };
    const azi_objs = [_]f64{ 90, 270 };
    const alt_objs = [_]f64{ 2, 8 };
    const azi_suns = [_]f64{ 100, 280 };
    const azi_moons = [_]f64{ 60, 200 };
    const alt_moons = [_]f64{ -5, 15 };
    for (0..sites.len) |s| {
        for (0..duts.len) |d| {
            for (0..3) |n| {
                for (0..4) |f| {
                    const a = (d + n + f) % 5;
                    const o = (s + n + f) % 4;
                    var dgeo: [3]f64 = .{ sites[s][0], sites[s][1], sites[s][2] };
                    var datm: [4]f64 = .{ atms[a][0], atms[a][1], atms[a][2], atms[a][3] };
                    var dobs: [6]f64 = .{ obss[o][0], obss[o][1], obss[o][2], obss[o][3], obss[o][4], obss[o][5] };
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var dret: f64 = 0;
                    const retval = swehel.swe_topo_arcus_visionis(duts[d], &dgeo, &datm, &dobs, helflags[f], mags[n], azi_objs[f % 2], alt_objs[f % 2], azi_suns[f % 2], azi_moons[f % 2], alt_moons[f % 2], &dret, &serr, &swed, models, &dctx, &cctx, &hctx);
                    _ = printf("a %.17g %d %d %d %d %.17g %.17g %.17g %.17g %.17g %.17g -> %d", duts[d], @as(c_int, @intCast(s)), @as(c_int, @intCast(a)), @as(c_int, @intCast(o)), helflags[f], mags[n], azi_objs[f % 2], alt_objs[f % 2], azi_suns[f % 2], azi_moons[f % 2], alt_moons[f % 2], retval);
                    _ = printf(" %.17g", dret);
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

    for (0..3) |s| {
        for (0..duts.len) |d| {
            for (0..3) |n| {
                for (0..4) |f| {
                    const a = (d + n + f) % 5;
                    const o = (s + n + f) % 4;
                    var dgeo: [3]f64 = .{ sites[s][0], sites[s][1], sites[s][2] };
                    var datm: [4]f64 = .{ atms[a][0], atms[a][1], atms[a][2], atms[a][3] };
                    var dobs: [6]f64 = .{ obss[o][0], obss[o][1], obss[o][2], obss[o][3], obss[o][4], obss[o][5] };
                    var serr: [256]u8 = [_]u8{0} ** 256;
                    var dang: [3]f64 = [_]f64{0} ** 3;
                    const retval = swehel.swe_heliacal_angle(duts[d], &dgeo, &datm, &dobs, helflags[f], mags[n], azi_objs[f % 2], azi_suns[f % 2], azi_moons[f % 2], alt_moons[f % 2], &dang, &serr, &swed, models, &dctx, &cctx, &hctx);
                    _ = printf("m %.17g %d %d %d %d %.17g %.17g %.17g %.17g %.17g -> %d", duts[d], @as(c_int, @intCast(s)), @as(c_int, @intCast(a)), @as(c_int, @intCast(o)), helflags[f], mags[n], azi_objs[f % 2], azi_suns[f % 2], azi_moons[f % 2], alt_moons[f % 2], retval);
                    for (dang) |v| _ = printf(" %.17g", v);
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

    const types = [_]i32{ 1, 2, 3, 4 };
    for (0..3) |s| {
        for (0..duts.len) |d| {
            for (0..4) |n| {
                for (0..4) |f| {
                    for (0..types.len) |t| {
                        const a = (d + n + f + t) % 5;
                        const o = (s + n + f) % 4;
                        var dgeo: [3]f64 = .{ sites[s][0], sites[s][1], sites[s][2] };
                        var datm: [4]f64 = .{ atms[a][0], atms[a][1], atms[a][2], atms[a][3] };
                        var dobs: [6]f64 = .{ obss[o][0], obss[o][1], obss[o][2], obss[o][3], obss[o][4], obss[o][5] };
                        var serr: [256]u8 = [_]u8{0} ** 256;
                        var darr: [40]f64 = [_]f64{0} ** 40;
                        var name_buf: [256]u8 = [_]u8{0} ** 256;
                        @memcpy(name_buf[0..names[n].len], names[n]);
                        name_buf[names[n].len] = 0;
                        const nlen = names[n].len;
                        const retval = swehel.swe_heliacal_pheno_ut(duts[d], &dgeo, &datm, &dobs, name_buf[0..nlen], types[t], helflags[f], &darr, &serr, &swed, models, &dctx, &cctx, &hctx);
                        _ = printf("f %.17g %d %d %d %d %d '%s' -> %d", duts[d], @as(c_int, @intCast(s)), @as(c_int, @intCast(a)), @as(c_int, @intCast(o)), helflags[f], types[t], names[n].ptr, retval);
                        for (darr[0..28]) |v| _ = printf(" %.17g", v);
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

    const htypes = [_]i32{ 1, 2, 3, 4 };
    const hduts = [_]f64{ 2451544.5, 2461000.5 };
    const hflags = [_]i32{ 2, 2 | 65536, 2 | 131072, 2 | 262144, 2 | 524288, 2 | 256 };
    const hnames_idx = [_]usize{ 1, 3, 4, 5 };
    for (0..2) |s| {
        for (0..hduts.len) |d| {
            for (0..hnames_idx.len) |n| {
                for (0..hflags.len) |f| {
                    for (0..htypes.len) |t| {
                        const a: usize = 1;
                        const o: usize = 0;
                        var dgeo: [3]f64 = .{ sites[s][0], sites[s][1], sites[s][2] };
                        var datm: [4]f64 = .{ atms[a][0], atms[a][1], atms[a][2], atms[a][3] };
                        var dobs: [6]f64 = .{ obss[o][0], obss[o][1], obss[o][2], obss[o][3], obss[o][4], obss[o][5] };
                        var serr: [256]u8 = [_]u8{0} ** 256;
                        var dret: [10]f64 = [_]f64{0} ** 10;
                        var name_buf: [256]u8 = [_]u8{0} ** 256;
                        const src = names[hnames_idx[n]];
                        @memcpy(name_buf[0..src.len], src);
                        name_buf[src.len] = 0;
                        const nlen = src.len;
                        const retval = swehel.swe_heliacal_ut(hduts[d], &dgeo, &datm, &dobs, name_buf[0..nlen], htypes[t], hflags[f], &dret, &serr, &swed, models, &dctx, &cctx, &hctx);
                        _ = printf("h %.17g %d %d %d %d %d '%s' -> %d", hduts[d], @as(c_int, @intCast(s)), @as(c_int, @intCast(a)), @as(c_int, @intCast(o)), hflags[f], htypes[t], src.ptr, retval);
                        for (dret[0..3]) |v| _ = printf(" %.17g", v);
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
}
