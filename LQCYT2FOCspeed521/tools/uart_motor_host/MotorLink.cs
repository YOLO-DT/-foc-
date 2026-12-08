using System;
using System.Diagnostics;
using System.IO.Ports;
using System.Threading;

namespace UartMotorHost
{
    internal sealed class MotorLink : IDisposable
    {
        private readonly object sync = new object();
        private readonly Stopwatch clock = new Stopwatch();
        private readonly StatusParser parser = new StatusParser();
        private SerialPort port;
        private Thread worker;
        private bool closing;
        private bool armed;
        private bool mitObserved;
        private bool urgentStop;
        private long firstMitSent = -1;
        private long lastStatusTime = -1;
        private MotorStatus lastStatus;
        private byte sequence;
        private float qTarget;
        private float dqTarget;
        private float kpTarget;
        private float kdTarget;
        private float iqTarget;

        public event Action<MotorStatus> StatusReceived;
        public event Action<string> Message;

        public bool Connected { get { lock (sync) return port != null && port.IsOpen && !closing; } }
        public bool Armed { get { lock (sync) return armed; } }

        public void Connect(string name)
        {
            lock (sync)
            {
                if (port != null) throw new InvalidOperationException("串口已连接");
                port = new SerialPort(name, 460800, Parity.None, 8, StopBits.One);
                port.Handshake = Handshake.None;
                port.ReadTimeout = 10;
                port.WriteTimeout = 20;
                port.DtrEnable = false;
                port.RtsEnable = false;
                try { port.Open(); port.DiscardInBuffer(); }
                catch { port.Dispose(); port = null; throw; }
                closing = false; armed = false; mitObserved = false; urgentStop = true;
                firstMitSent = -1; lastStatusTime = -1; lastStatus = null; sequence = 0;
                parser.Reset();
                clock.Restart();
                worker = new Thread(Work);
                worker.IsBackground = true;
                worker.Name = "UART motor link";
                worker.Start();
            }
            Emit("已连接 " + name + "；持续发送 STOP，等待有效反馈");
        }

        public bool Arm(float kp, float kd, out string reason)
        {
            lock (sync)
            {
                if (port == null || !port.IsOpen || closing) { reason = "串口未连接"; return false; }
                if (armed) { reason = "已经处于 MIT"; return false; }
                if (lastStatus == null || clock.ElapsedMilliseconds - lastStatusTime > 60)
                { reason = "没有 60 ms 内的有效反馈"; return false; }
                if (lastStatus.Mode != Protocol.StopMode || lastStatus.Result != 0 || lastStatus.Fault != 0)
                { reason = "电机未处于无故障 STOP，或最近命令未被接受"; return false; }
                if (!Protocol.Finite(kp) || kp < 0 || kp > 10 || !Protocol.Finite(kd) || kd < 0 || kd > 1)
                { reason = "Kp/Kd 超出协议范围"; return false; }
                qTarget = lastStatus.Position;
                dqTarget = 0; iqTarget = 0; kpTarget = kp; kdTarget = kd;
                armed = true; mitObserved = false; firstMitSent = -1;
                reason = "MIT 启动：先以当前位置、零速度和零前馈保持";
            }
            Emit(reason);
            return true;
        }

        public bool Apply(float offset, float dq, float kp, float kd, float iq, out string reason)
        {
            lock (sync)
            {
                if (!armed || !mitObserved || lastStatus == null) { reason = "先等待 MIT 被板端确认"; return false; }
                if (clock.ElapsedMilliseconds - lastStatusTime > 60) { reason = "反馈过期"; return false; }
                if (!Protocol.Finite(offset) || Math.Abs(offset) > 0.05f ||
                    !Protocol.Finite(dq) || Math.Abs(dq) > 5 ||
                    !Protocol.Finite(kp) || kp < 0 || kp > 10 ||
                    !Protocol.Finite(kd) || kd < 0 || kd > 1 ||
                    !Protocol.Finite(iq) || Math.Abs(iq) > 1)
                { reason = "参数超出范围：|位置增量|≤0.05 rad，|速度|≤5，Kp 0~10，Kd 0~1，|Iq 前馈|≤1 A"; return false; }
                qTarget = lastStatus.Position + offset;
                dqTarget = dq; kpTarget = kp; kdTarget = kd; iqTarget = iq;
                reason = string.Format(System.Globalization.CultureInfo.InvariantCulture,
                    "新目标 q={0:F4} rad，dq={1:F3} rad/s，Kp={2:F3}，Kd={3:F3}，Iq_ff={4:F3} A",
                    qTarget, dqTarget, kpTarget, kdTarget, iqTarget);
            }
            Emit(reason);
            return true;
        }

        public void Stop()
        {
            lock (sync) { armed = false; mitObserved = false; urgentStop = true; }
            Emit("人工 STOP");
        }

        public void Disconnect()
        {
            Thread toJoin;
            lock (sync)
            {
                if (port == null) return;
                armed = false; closing = true; urgentStop = true;
                toJoin = worker;
            }
            if (toJoin != null && toJoin != Thread.CurrentThread)
            {
                if (!toJoin.Join(500))
                {
                    try { port.Close(); } catch { }
                    toJoin.Join(500);
                }
            }
        }

        private void Work()
        {
            byte[] readBuffer = new byte[512];
            long nextSend = 0;
            try
            {
                while (true)
                {
                    lock (sync) { if (closing) break; }
                    int available = port.BytesToRead;
                    if (available > 0)
                    {
                        int n = port.Read(readBuffer, 0, Math.Min(available, readBuffer.Length));
                        parser.Feed(readBuffer, n, OnStatus);
                    }
                    long now = clock.ElapsedMilliseconds;
                    bool send;
                    string stopReason = null;
                    lock (sync)
                    {
                        if (armed && (lastStatusTime < 0 || now - lastStatusTime > 80))
                            stopReason = "反馈超过 80 ms 未更新，已 STOP";
                        else if (armed && firstMitSent >= 0 && !mitObserved && now - firstMitSent > 70)
                            stopReason = "70 ms 内未确认 MIT，已 STOP";
                        else if (armed && lastStatus != null && Math.Abs(qTarget - lastStatus.Position) > 0.09f)
                            stopReason = "位置误差超过 0.09 rad，已 STOP";
                        if (stopReason != null) { armed = false; mitObserved = false; urgentStop = true; }
                        send = urgentStop || now >= nextSend;
                    }
                    if (stopReason != null) Emit(stopReason);
                    if (send)
                    {
                        lock (sync)
                        {
                            byte mode = armed ? Protocol.MitMode : Protocol.StopMode;
                            byte[] frame = Protocol.Command(sequence++, mode,
                                armed ? qTarget : 0, armed ? dqTarget : 0,
                                armed ? kpTarget : 0, armed ? kdTarget : 0,
                                armed ? iqTarget : 0);
                            port.Write(frame, 0, frame.Length);
                            if (mode == Protocol.MitMode && firstMitSent < 0) firstMitSent = now;
                            urgentStop = false;
                        }
                        nextSend = now + 10;
                    }
                    Thread.Sleep(1);
                }
            }
            catch (Exception ex)
            {
                Emit("串口通信中断：" + ex.Message);
            }
            finally
            {
                try
                {
                    for (int i = 0; i < 3 && port.IsOpen; i++)
                    {
                        byte[] frame = Protocol.Command(sequence++, Protocol.StopMode, 0, 0, 0, 0, 0);
                        port.Write(frame, 0, frame.Length);
                        Thread.Sleep(5);
                    }
                }
                catch { }
                lock (sync)
                {
                    armed = false; mitObserved = false; closing = true;
                    if (port != null) { try { port.Close(); } catch { } port.Dispose(); port = null; }
                    worker = null;
                }
                Emit("串口已断开；板端也会在无有效命令 100 ms 后 STOP");
            }
        }

        private void OnStatus(MotorStatus status)
        {
            string stopReason = null;
            lock (sync)
            {
                lastStatus = status;
                lastStatusTime = clock.ElapsedMilliseconds;
                if (armed)
                {
                    if (status.Fault != 0 || status.Result != 0)
                        stopReason = "板端报告故障或命令拒绝，已 STOP";
                    else if (status.Mode == Protocol.MitMode) mitObserved = true;
                    else if (mitObserved) stopReason = "板端退出 MIT，已 STOP";
                    if (stopReason != null) { armed = false; mitObserved = false; urgentStop = true; }
                }
            }
            if (stopReason != null) Emit(stopReason);
            Action<MotorStatus> handler = StatusReceived;
            if (handler != null) handler(status);
        }

        private void Emit(string text)
        {
            Action<string> handler = Message;
            if (handler != null) handler(text);
        }

        public void Dispose() { Disconnect(); }
    }
}
