const std = @import("std");
const lib = @import("../swephlib.zig");
const plan = @import("../swemplan.zig");
const sweph = @import("../sweph.zig");

extern "c" fn printf(format: [*:0]const u8, ...) c_int;

fn oecFor(tjd: f64) lib.Eps {
    var e = lib.Eps{};
    e.teps = tjd;
    e.eps = lib.swi_epsiln(tjd, 0, .{});
    e.seps = lib.swe_shim_sin(e.eps);
    e.ceps = lib.swe_shim_cos(e.eps);
    return e;
}
fn oec2000() lib.Eps {
    var e = lib.Eps{};
    e.teps = lib.J2000;
    e.eps = lib.swi_epsiln(lib.J2000, 0, .{});
    e.seps = lib.swe_shim_sin(e.eps);
    e.ceps = lib.swe_shim_cos(e.eps);
    return e;
}

pub fn main() !void {
    const ipnis = [_]i32{ 0, 2, 3, 4, 5, 6, 7, 8, 9 }; // SEI_EMB, MERCURY, VENUS, MARS, JUPITER, SATURN, URANUS, NEPTUNE, PLUTO
    const MOSHPLEPH_START: f64 = 625000.5;
    const MOSHPLEPH_END: f64 = 2818000.5;
    const start: f64 = MOSHPLEPH_START - 0.3;
    const end: f64 = MOSHPLEPH_END + 0.3;
    const step: f64 = 101.3;

    var swed = sweph.Swed{};
    const o2k = oec2000();

    const n: i64 = @intFromFloat((end - start) / step);
    var k: i64 = 0;
    while (k <= n) : (k += 1) {
        const tjd = start + @as(f64, @floatFromInt(k)) * step;
        const oec = oecFor(tjd);
        for (ipnis) |ipli| {
            var xp: [6]f64 = [_]f64{0} ** 6;
            var xe: [6]f64 = [_]f64{0} ** 6;
            var serr: [256]u8 = [_]u8{0} ** 256;
            const retc = plan.swi_moshplan(tjd, @intCast(ipli), false, &xp, &xe, &oec, &o2k, .{}, &serr, &swed);
            _ = printf("A %d %.17g -> %d", ipli, tjd, retc);
            for (xp) |v| _ = printf(" %.17g", v);
            for (xe) |v| _ = printf(" %.17g", v);
            const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
            _ = printf(
                " serr='",
            );
            for (serr[0..serr_len]) |c| {
                if (c == '\n') {
                    _ = printf("\\n");
                } else {
                    _ = printf("%c", @as(c_int, c));
                }
            }
            _ = printf("'\n");
        }
    }
    // boundary / error cases
    {
        const edges = [_]f64{
            MOSHPLEPH_START - 0.3,
            MOSHPLEPH_START - 0.3 + 1e-9,
            MOSHPLEPH_START - 0.3 - 1e-9,
            MOSHPLEPH_START - 0.8,
            MOSHPLEPH_END + 0.3,
            MOSHPLEPH_END + 0.3 - 1e-9,
            MOSHPLEPH_END + 0.3 + 1e-9,
            lib.J2000,
        };
        for (edges) |tjd| {
            const oec = oecFor(tjd);
            for (ipnis) |ipli| {
                var xp: [6]f64 = [_]f64{0} ** 6;
                var xe: [6]f64 = [_]f64{0} ** 6;
                var serr: [256]u8 = [_]u8{0} ** 256;
                const retc = plan.swi_moshplan(tjd, @intCast(ipli), false, &xp, &xe, &oec, &o2k, .{}, &serr, &swed);
                _ = printf("A %d %.17g -> %d", ipli, tjd, retc);
                for (xp) |v| _ = printf(" %.17g", v);
                for (xe) |v| _ = printf(" %.17g", v);
                const serr_len = std.mem.indexOfScalar(u8, &serr, 0) orelse 0;
                _ = printf(
                    " serr='",
                );
                for (serr[0..serr_len]) |c| {
                    if (c == '\n') {
                        _ = printf("\\n");
                    } else {
                        _ = printf("%c", @as(c_int, c));
                    }
                }
                _ = printf("'\n");
            }
        }
    }
}
