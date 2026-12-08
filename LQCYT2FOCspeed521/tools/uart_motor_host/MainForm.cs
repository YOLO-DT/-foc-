using System;
using System.Drawing;
using System.Globalization;
using System.IO.Ports;
using System.Linq;
using System.Windows.Forms;

namespace UartMotorHost
{
    internal sealed class MainForm : Form
    {
        private readonly MotorLink link = new MotorLink();
        private readonly ComboBox ports = new ComboBox();
        private readonly Button connect = new Button();
        private readonly Button arm = new Button();
        private readonly Button apply = new Button();
        private readonly Button stop = new Button();
        private readonly TextBox offset = new TextBox();
        private readonly TextBox velocity = new TextBox();
        private readonly TextBox kp = new TextBox();
        private readonly TextBox kd = new TextBox();
        private readonly TextBox iq = new TextBox();
        private readonly Label state = new Label();
        private readonly Label feedback = new Label();
        private readonly ListBox log = new ListBox();
        private readonly Timer uiTimer = new Timer();

        public MainForm()
        {
            Text = "龙邱 UART MIT 电流域调试上位机";
            ClientSize = new Size(720, 530);
            MinimumSize = new Size(736, 569);
            Font = new Font("Microsoft YaHei UI", 9F);
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;

            Label title = LabelAt("ZH3620-1 · ID 0x56 · 460800 8N1 · Iq 限幅 ±1 A", 15, 12, 680, 27);
            title.Font = new Font(Font, FontStyle.Bold);
            Controls.Add(title);
            Controls.Add(LabelAt("串口", 16, 52, 45, 26));
            ports.SetBounds(65, 49, 135, 26); ports.DropDownStyle = ComboBoxStyle.DropDownList; Controls.Add(ports);
            Button refresh = ButtonAt("刷新", 208, 48, 68, 29, delegate { RefreshPorts(); });
            Controls.Add(refresh);
            connect.SetBounds(285, 48, 95, 29); connect.Text = "连接";
            connect.Click += delegate
            {
                try
                {
                    if (link.Connected) link.Disconnect();
                    else if (ports.SelectedItem != null) link.Connect(ports.SelectedItem.ToString());
                    else MessageBox.Show("请先选择串口");
                }
                catch (Exception ex) { MessageBox.Show("串口操作失败：" + ex.Message); }
                UpdateButtons();
            };
            Controls.Add(connect);

            state.SetBounds(16, 91, 680, 27); state.Text = "未连接 · STOP"; Controls.Add(state);
            feedback.SetBounds(16, 123, 680, 78);
            feedback.Text = "等待反馈"; feedback.BorderStyle = BorderStyle.FixedSingle;
            feedback.Padding = new Padding(8); Controls.Add(feedback);

            Controls.Add(LabelAt("目标位置增量 Δq (rad)，相对按下“应用”时的实测位置", 16, 213, 400, 24));
            PutInput(offset, "0.010", 450, 210);
            Controls.Add(LabelAt("目标速度 dq_ref (rad/s)", 16, 245, 300, 24));
            PutInput(velocity, "0", 450, 242);
            Controls.Add(LabelAt("Kp (A/rad)", 16, 277, 300, 24));
            PutInput(kp, "1.0", 450, 274);
            Controls.Add(LabelAt("Kd (A·s/rad)", 16, 309, 300, 24));
            PutInput(kd, "0.05", 450, 306);
            Controls.Add(LabelAt("Iq 前馈 (A)，不是 N·m", 16, 341, 300, 24));
            PutInput(iq, "0", 450, 338);

            arm = ButtonAt("进入 MIT · 当前位置", 16, 380, 188, 35, Arm);
            apply = ButtonAt("应用五参数", 215, 380, 140, 35, Apply);
            stop = ButtonAt("STOP / 急停", 520, 380, 180, 35, delegate { link.Stop(); UpdateButtons(); });
            stop.BackColor = Color.MistyRose;
            Controls.Add(arm); Controls.Add(apply); Controls.Add(stop);
            Controls.Add(LabelAt("板端上电后须按项目校准流程操作；断开功率输出先验证通信。", 16, 422, 680, 23));
            log.SetBounds(16, 449, 684, 65); Controls.Add(log);

            link.StatusReceived += OnStatus;
            link.Message += OnMessage;
            uiTimer.Interval = 100;
            uiTimer.Tick += delegate { UpdateButtons(); };
            uiTimer.Start();
            RefreshPorts();
            UpdateButtons();
        }

        private static Label LabelAt(string text, int x, int y, int width, int height)
        {
            Label label = new Label(); label.Text = text; label.SetBounds(x, y, width, height); return label;
        }

        private static Button ButtonAt(string text, int x, int y, int width, int height, EventHandler action)
        {
            Button button = new Button(); button.Text = text; button.SetBounds(x, y, width, height);
            button.Click += action; return button;
        }

        private void PutInput(TextBox box, string value, int x, int y)
        {
            box.SetBounds(x, y, 170, 26); box.Text = value; Controls.Add(box);
        }

        private void RefreshPorts()
        {
            string previous = ports.SelectedItem == null ? null : ports.SelectedItem.ToString();
            string[] names = SerialPort.GetPortNames().OrderBy(x => x).ToArray();
            ports.Items.Clear(); ports.Items.AddRange(names);
            if (names.Length > 0) ports.SelectedItem = names.Contains(previous) ? previous : names[0];
        }

        private static bool Number(TextBox box, out float value)
        {
            return float.TryParse(box.Text.Trim(), NumberStyles.Float, CultureInfo.InvariantCulture, out value)
                && Protocol.Finite(value);
        }

        private void Arm(object sender, EventArgs args)
        {
            float p, d;
            if (!Number(kp, out p) || !Number(kd, out d)) { MessageBox.Show("Kp/Kd 必须是有限数字，使用小数点 ."); return; }
            string reason;
            if (!link.Arm(p, d, out reason)) MessageBox.Show(reason);
            UpdateButtons();
        }

        private void Apply(object sender, EventArgs args)
        {
            float x, v, p, d, f;
            if (!Number(offset, out x) || !Number(velocity, out v) ||
                !Number(kp, out p) || !Number(kd, out d) || !Number(iq, out f))
            { MessageBox.Show("五个参数必须是有限数字，使用小数点 ."); return; }
            string reason;
            if (!link.Apply(x, v, p, d, f, out reason)) MessageBox.Show(reason);
            UpdateButtons();
        }

        private void OnStatus(MotorStatus value)
        {
            if (IsDisposed || !IsHandleCreated) return;
            BeginInvoke((Action)delegate
            {
                feedback.Text = string.Format(CultureInfo.InvariantCulture,
                    "模式: {0}    最近结果: {1}    序号: {2}\r\n故障: 0x{3:X16}\r\n位置: {4:F5} rad    速度: {5:F4} rad/s    Iq: {6:F4} A",
                    value.Mode == Protocol.MitMode ? "MIT" : "STOP", ResultName(value.Result), value.Sequence,
                    value.Fault, value.Position, value.Velocity, value.Iq);
            });
        }

        private static string ResultName(byte result)
        {
            switch (result)
            {
                case 0: return "0 已接受";
                case 1: return "1 坏帧";
                case 2: return "2 电机 ID 错误";
                case 3: return "3 参数非法";
                case 4: return "4 未就绪/未校准";
                case 5: return "5 序号过旧";
                case 6: return "6 通信超时";
                case 7: return "7 模式不支持";
                case 8: return "8 按键急停锁存";
                default: return result.ToString(CultureInfo.InvariantCulture) + " 未知";
            }
        }

        private void OnMessage(string value)
        {
            if (IsDisposed || !IsHandleCreated) return;
            BeginInvoke((Action)delegate
            {
                log.Items.Add(DateTime.Now.ToString("HH:mm:ss.fff") + "  " + value);
                while (log.Items.Count > 100) log.Items.RemoveAt(0);
                log.TopIndex = log.Items.Count - 1;
                UpdateButtons();
            });
        }

        private void UpdateButtons()
        {
            bool connected = link.Connected;
            bool armed = link.Armed;
            connect.Text = connected ? "断开" : "连接";
            arm.Enabled = connected && !armed;
            apply.Enabled = connected && armed;
            stop.Enabled = connected;
            ports.Enabled = !connected;
            state.Text = connected ? (armed ? "已连接 · MIT 命令发送中" : "已连接 · STOP 命令发送中") : "未连接 · STOP";
            state.ForeColor = armed ? Color.DarkRed : Color.DarkGreen;
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            uiTimer.Stop();
            link.Dispose();
            base.OnFormClosing(e);
        }
    }
}
