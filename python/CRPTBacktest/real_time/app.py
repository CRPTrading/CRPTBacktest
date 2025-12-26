import asyncio
from dataclasses import dataclass, asdict
from typing import Dict, Tuple, Optional, Set, Any
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
import json
import websockets  # pip install websockets
from collections import deque
import pandas as pd

app = FastAPI()

TIMEFRAMES = [1, 5, 15, 60, 300]  # seconds; add what you need
HISTORY_LEN = 2000               # candles kept in memory per (instrument, tf)

executions = []

@dataclass
class Candle:
    t: int      # bucket start (epoch seconds)
    o: float
    h: float
    l: float
    c: float
    v: float

    def update(self, price: float, qty: float):
        self.c = price
        self.v += qty
        if price > self.h:
            self.h = price
        if price < self.l:
            self.l = price


class CandleBook:
    """
    Maintains current candle + history per (instrument, timeframe).
    """
    def __init__(self):
        self.current: Dict[Tuple[str, int], Candle] = {}
        self.history: Dict[Tuple[str, int], Any] = {}  # deque[Candle]

    def _bucket_start(self, ts: int, tf: int) -> int:
        return (ts // tf) * tf

    def ingest_trade(self, instrument: str, ts: int, price: float, qty: float):
        updates = []  # list of (instrument, tf, candle, is_final)

        for tf in TIMEFRAMES:
            key = (instrument, tf)
            bt = self._bucket_start(ts, tf)
            cur = self.current.get(key)

            if cur is None:
                cur = Candle(t=bt, o=price, h=price, l=price, c=price, v=0.0)
                self.current[key] = cur

            # If trade belongs to a NEW bucket, finalize previous candle and start a new one
            if bt > cur.t:
                # finalize old
                updates.append((instrument, tf, cur, True))
                self._push_history(key, cur)

                # start new
                cur = Candle(t=bt, o=price, h=price, l=price, c=price, v=0.0)
                self.current[key] = cur

            # If trade is older than current bucket (out-of-order),
            # simplest approach: ignore or handle separately.
            if bt < cur.t:
                continue

            # update current
            cur.update(price, qty)
            updates.append((instrument, tf, cur, False))

        return updates

    def _push_history(self, key, candle: Candle):
        dq = self.history.get(key)
        if dq is None:
            dq = deque(maxlen=HISTORY_LEN)
            self.history[key] = dq
        dq.append(candle)

    def get_history(self, instrument: str, tf: int):
        key = (instrument, tf)
        dq = self.history.get(key, deque())
        # include current candle at end (non-final) for initial render if desired
        cur = self.current.get(key)
        out = list(dq)
        if cur is not None:
            out.append(cur)
        return out


class ConnectionManager:
    def __init__(self):
        self.clients: Set[WebSocket] = set()

    async def connect(self, ws: WebSocket):
        await ws.accept()
        self.clients.add(ws)

    def disconnect(self, ws: WebSocket):
        self.clients.discard(ws)

    async def broadcast(self, msg: dict):
        if not self.clients:
            return
        data = json.dumps(msg)
        dead = []
        for ws in self.clients:
            try:
                await ws.send_text(data)
            except Exception:
                dead.append(ws)
        for ws in dead:
            self.disconnect(ws)


manager = ConnectionManager()
book = CandleBook()
trade_queue: asyncio.Queue = asyncio.Queue(maxsize=100_000)
execution_queue: asyncio.Queue = asyncio.Queue(maxsize=100_000)

PNL = 0

async def upstream_trade_reader():
    """
    Connect to your upstream WebSocket and push trades into trade_queue.
    Replace URL and subscription logic with your real feed.
    """
    url = "ws://127.0.0.1:9002"
    async with websockets.connect(url, ping_interval=20) as ws:
        # Example: await ws.send(json.dumps({"type": "subscribe", "channel": "trades"}))
        async for raw in ws:
            #try:
                trade = json.loads(raw)
                # basic validation
                if trade.get("type") == "OrderExecuted":
                    print(trade, '\n')
                    executions.append(trade)
                    df = pd.DataFrame(executions)
                    df.to_csv("results.csv", index = None)
                    
                    import warnings
                    warnings.filterwarnings("ignore")
                    df['side'].replace({'Buy':-1, 'Sell': 1}, inplace = True)
                    position = -sum(df['side']*df['filled_qty'])
                    print("POSITION:", position)
                    if position == 0:
                        global PNL
                        PNL = (df['side']*df['filled_qty']*df['last_exec_price']).sum()
                        print("OVERALL PNL: ", PNL)

                if trade.get("type") != "Trade":
                    continue
                await trade_queue.put(trade)
            #except Exception:
            #    continue


async def trade_processor():
    while True:
        trade = await trade_queue.get()
        instrument = trade["instrument"]
        ts = int(trade["event_timestamp"])/1000      # seconds assumed
        price = float(trade["price"])
        qty = float(trade["qty"])

        updates = book.ingest_trade(instrument, ts, price, qty)
        for inst, tf, candle, is_final in updates:
            await manager.broadcast({
                "type": "candle",
                "instrument": inst,
                "tf": tf,
                "candle": asdict(candle),
                "is_final": is_final,
            })

async def execution_processor():
    while True:
        execution = await execution_queue.get()

        await manager.broadcast(execution)


@app.on_event("startup")
async def startup():
    asyncio.create_task(upstream_trade_reader())
    asyncio.create_task(trade_processor())


@app.websocket("/ws")
async def ws_endpoint(ws: WebSocket):
    await manager.connect(ws)
    try:
        # Optional: accept subscribe messages from client like {"instrument":"X","tf":60}
        # and filter broadcasts accordingly.
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        manager.disconnect(ws)


@app.get("/history")
def history(instrument: str, tf: int):
    candles = book.get_history(instrument, tf)
    return {"instrument": instrument, "tf": tf, "candles": [asdict(c) for c in candles]}

from fastapi.staticfiles import StaticFiles

app.mount("/", StaticFiles(directory="static", html=True), name="static")