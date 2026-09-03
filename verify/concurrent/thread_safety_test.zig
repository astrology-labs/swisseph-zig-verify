//! Thread-safety test for the swisseph-zig core API.
//!
//! Proves that concurrent swe_calc calls on SEPARATE Swed contexts produce
//! results identical to serial execution. This is the test the C library
//! could never pass on macOS (TLS is a no-op there).
//!
//! Requires Phase A of the concurrency fix (all module-level vars moved
//! into context structs). Run: zig test verify/concurrent/thread_safety_test.zig
const std = @import("std");
const swe = @import("swisseph");
const sweph = @import("sweph");
const swephlib = @import("swephlib");
const deltat = @import("deltat");

const N_THREADS = 4;
const N_CALLS = 50;

fn worker(ctx: *WorkerCtx) void {
    var xx: [6]f64 = undefined;
    var serr: [256]u8 = [_]u8{0} ** 256;
    var i: usize = 0;
    while (i < N_CALLS) : (i += 1) {
        const jd = 2451545.0 + @as(f64, @floatFromInt(ctx.thread_id)) * 1000.0 + @as(f64, @floatFromInt(i));
        _ = sweph.swe_calc(jd, 0, 0, &xx, ctx.swed, ctx.models, ctx.dctx, &serr);
        ctx.results[i] = xx[0];
        ctx.results[i + N_CALLS] = xx[1];
    }
}

const WorkerCtx = struct {
    thread_id: usize,
    swed: *sweph.Swed,
    models: swephlib.AstroModels,
    dctx: *deltat.DeltatCtx,
    results: [N_CALLS * 2]f64 = [_]f64{0} ** (N_CALLS * 2),
};

test "concurrent swe_calc produces serial-identical results" {
    const allocator = std.testing.allocator;
    var serial_results: [N_THREADS][N_CALLS * 2]f64 = undefined;

    // Serial reference
    for (0..N_THREADS) |tid| {
        var swed = sweph.Swed{};
        var dctx = deltat.DeltatCtx{};
        var ctx = WorkerCtx{ .thread_id = tid, .swed = &swed, .models = .{}, .dctx = &dctx };
        worker(&ctx);
        serial_results[tid] = ctx.results;
    }

    // Concurrent — independent contexts
    var contexts: [N_THREADS]WorkerCtx = undefined;
    var sweds: [N_THREADS]sweph.Swed = [_]sweph.Swed{.{}} ** N_THREADS;
    var dctxs: [N_THREADS]deltat.DeltatCtx = [_]deltat.DeltatCtx{.{}} ** N_THREADS;
    for (0..N_THREADS) |tid| {
        contexts[tid] = .{ .thread_id = tid, .swed = &sweds[tid], .models = .{}, .dctx = &dctxs[tid] };
    }

    var threads: [N_THREADS]std.Thread = undefined;
    for (0..N_THREADS) |tid| {
        threads[tid] = std.Thread.spawn(.{}, worker, .{&contexts[tid]}) catch unreachable;
    }
    for (0..N_THREADS) |tid| threads[tid].join();

    // Compare
    for (0..N_THREADS) |tid| {
        for (0..N_CALLS * 2) |i| {
            const serial = serial_results[tid][i];
            const parallel = contexts[tid].results[i];
            if (serial != parallel) {
                std.debug.print("RACE: thread {} idx {}: serial {x} parallel {x}\n", .{ tid, i, @as(u64, @bitCast(serial)), @as(u64, @bitCast(parallel)) });
                return error.RaceConditionDetected;
            }
        }
    }
}

test "concurrent swedate is always safe (no shared state)" {
    // swedate has no mutable state — always safe
    const T = 8;
    var results: [T]f64 = [_]f64{0} ** T;
    var threads: [T]std.Thread = undefined;
    for (0..T) |tid| {
        threads[tid] = std.Thread.spawn(.{}, struct {
            fn run(r: *f64, tid: usize) void {
                r.* = swe.julday(2000, 1, @intCast(tid + 1), 12.0, 1);
            }
        }.run, .{ &results[tid], tid }) catch unreachable;
    }
    for (0..T) |tid| threads[tid].join();
    for (0..T) |tid| {
        try std.testing.expect(results[tid] > 2451544.0 + @as(f64, @floatFromInt(tid)));
    }
}
