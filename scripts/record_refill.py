#!/usr/bin/env python3
"""Passively record GaggiMate refill telemetry (Python 3.11+, aiohttp)."""

import argparse
import asyncio
import csv
import json
import math
import sys
import time

import aiohttp

FIELDS = ("pr", "pw", "ct", "tt", "fl", "wp", "hp", "wl")


def numeric(value):
    if type(value) is int or (type(value) is float and math.isfinite(value)):
        return value
    return None


def sample(text):
    try:
        event = json.loads(text)
    except ValueError:
        return None
    if isinstance(event, dict) and event.get("tp") == "evt:status":
        row = [numeric(event.get(key)) for key in FIELDS]
        if any(value is not None for value in row):
            return row
    return None


async def record(host, output, timeout):
    with open(output, "x", newline="", encoding="utf-8") as file:
        writer = csv.writer(file)
        writer.writerow(("ms", *FIELDS))
        samples = 0
        deadline = asyncio.timeout(10)
        try:
            connector = aiohttp.TCPConnector(resolver=aiohttp.ThreadedResolver())
            async with deadline, aiohttp.ClientSession(connector=connector) as session:
                async with session.ws_connect(f"ws://{host}/ws") as ws:
                    deadline.reschedule(asyncio.get_running_loop().time() + timeout)
                    start = time.monotonic_ns()
                    async for msg in ws:
                        ms = (time.monotonic_ns() - start) // 1_000_000
                        if ms >= timeout * 1000:
                            break
                        if msg.type == aiohttp.WSMsgType.ERROR:
                            raise msg.data
                        if msg.type == aiohttp.WSMsgType.TEXT:
                            row = sample(msg.data)
                            if row is not None:
                                writer.writerow((ms, *row))
                                samples += 1
                                file.flush()
                    else:
                        print("WebSocket closed before timeout; recording may be incomplete", file=sys.stderr)
        except TimeoutError:
            if not deadline.expired():
                raise
        if not samples:
            raise OSError("No status samples received; check device connection")
        print(f"Recorded {samples} status samples")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", help="hostname or IP, optionally with port")
    parser.add_argument("output", help="new CSV file")
    parser.add_argument("--timeout", type=float, default=60, help="maximum seconds (default: 60)")
    args = parser.parse_args()
    if not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error("--timeout must be positive and finite")
    try:
        asyncio.run(record(args.host, args.output, args.timeout))
    except (OSError, aiohttp.ClientError) as exc:
        parser.exit(1, f"{parser.prog}: {exc}\n")


if __name__ == "__main__":
    main()
