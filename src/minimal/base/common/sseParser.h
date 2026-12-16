#pragma once

// 对位 VSCode `src/vs/base/common/sseParser.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `ISSEEvent`（sseParser.ts:14）、`SSEEventHandler`（:39）、`Chr`（:41）、`SSEParser`（:51）。
//
// 语言映射：
//   - `Uint8Array` 落成 `QByteArray`；基准 `TextDecoder('utf-8')` 的流式解码在本仓以
//     “拼接同一行已攒字节后整行 fromUtf8” 承载：行边界切分保证多字节字符不被截断，
//     上一行残留字节由 `buffer` 带到下一行拼接。
//   - `readonly` 字段与 `id?` / `retry?` 可选字段落成 `std::optional`。
//   - `SSEEventHandler` 函数类型落成 `std::function`。
//   - 基准 `const enum Chr` 落成 `enum class Chr`（强类型，显式取值）。

#include <QByteArray>
#include <QChar>
#include <QRegularExpression>
#include <QString>

#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

/**
 * Represents an event dispatched from an SSE stream.
 */
// 对位 sseParser.ts:14 ISSEEvent。
struct ISSEEvent
{
    // The event type. If not specified, the type is "message".
    QString type;

    // The event data.
    QString data;

    // The last event ID, used for reconnection.
    std::optional<QString> id;

    // Reconnection time in milliseconds.
    std::optional<int> retry;
};

// 对位 sseParser.ts:39 SSEEventHandler：事件派发回调。
using SSEEventHandler = std::function<void(const ISSEEvent &event)>;

// 对位 sseParser.ts:41 Chr。
enum class Chr : int
{
    CR = 13,    // '\r'
    LF = 10,    // '\n'
    COLON = 58, // ':'
    SPACE = 32, // ' '
};

/**
 * Parser for Server-Sent Events (SSE) streams.
 */
// 对位 sseParser.ts:51 SSEParser。
class SSEParser
{
public:
    // 对位 sseParser.ts:65 constructor(onEvent)。
    explicit SSEParser(SSEEventHandler onEvent) : onEventHandler(std::move(onEvent)) {}

    // 对位 sseParser.ts:73 getLastEventId()。
    std::optional<QString> getLastEventId() const { return this->lastEventIdBuffer; }

    // 对位 sseParser.ts:79 getReconnectionTime()。
    std::optional<int> getReconnectionTime() const { return this->reconnectionTime; }

    // 对位 sseParser.ts:87 feed(chunk)：喂入一段 SSE 流字节。
    void feed(const QByteArray &chunk)
    {
        if (chunk.isEmpty())
        {
            return;
        }

        int offset = 0;

        // If the data stream was bifurcated between a CR and LF, avoid processing the CR as an extra newline
        if (this->endedOnCR && chunk.at(0) == static_cast<char>(Chr::LF))
        {
            offset++;
        }
        this->endedOnCR = false;

        // Process complete lines from the buffer
        while (offset < chunk.size())
        {
            const int indexCR = chunk.indexOf(static_cast<char>(Chr::CR), offset);
            const int indexLF = chunk.indexOf(static_cast<char>(Chr::LF), offset);
            const int index = indexCR == -1 ? indexLF : (indexLF == -1 ? indexCR : std::min(indexCR, indexLF));
            if (index == -1)
            {
                break;
            }

            QByteArray bytes;
            for (const QByteArray &buf : this->buffer)
            {
                bytes += buf;
            }
            // Decode the terminator to replace incomplete UTF-8 without resetting stream-wide BOM handling.
            bytes += chunk.mid(offset, index + 1 - offset);
            bytes.chop(1);
            this->processLine(QString::fromUtf8(bytes));

            this->buffer.clear();
            offset = index + (chunk.at(index) == static_cast<char>(Chr::CR) && index + 1 < chunk.size() &&
                                      chunk.at(index + 1) == static_cast<char>(Chr::LF)
                                  ? 2
                                  : 1);
        }

        if (offset < chunk.size())
        {
            this->buffer.push_back(chunk.mid(offset));
        }
        else
        {
            this->endedOnCR = chunk.at(chunk.size() - 1) == static_cast<char>(Chr::CR);
        }
    }

    /**
     * Resets the parser state.
     */
    // 对位 sseParser.ts:238 reset()。
    void reset()
    {
        this->dataBuffer.clear();
        this->eventTypeBuffer.clear();
        this->currentEventId = std::nullopt;
        // Note: lastEventIdBuffer is not reset as it's used for reconnection
    }

private:
    /**
     * Processes a single line from the SSE stream.
     */
    // 对位 sseParser.ts:131 processLine(line)。
    void processLine(const QString &line)
    {
        if (line.isEmpty())
        {
            this->dispatchEvent();
            return;
        }

        if (line.startsWith(QLatin1Char(':')))
        {
            return;
        }

        // Parse the field name and value
        QString field;
        QString value;

        const int colonIndex = line.indexOf(QLatin1Char(':'));
        if (colonIndex == -1)
        {
            // Line with no colon - the entire line is the field name, value is empty
            field = line;
            value = QString();
        }
        else
        {
            // Line with a colon - split into field name and value
            field = line.left(colonIndex);
            value = line.mid(colonIndex + 1);

            // If value starts with a space, remove it
            if (value.startsWith(QLatin1Char(' ')))
            {
                value = value.mid(1);
            }
        }

        this->processField(field, value);
    }

    /**
     * Processes a field with the given name and value.
     */
    // 对位 sseParser.ts:166 processField(field, value)。
    void processField(const QString &field, const QString &value)
    {
        if (field == QStringLiteral("event"))
        {
            this->eventTypeBuffer = value;
        }
        else if (field == QStringLiteral("data"))
        {
            // Append the value to the data buffer, followed by a newline
            this->dataBuffer += value;
            this->dataBuffer += QLatin1Char('\n');
        }
        else if (field == QStringLiteral("id"))
        {
            // If the field value doesn't contain NULL, set the last event ID buffer
            if (!value.contains(QChar(u'\0')))
            {
                this->currentEventId = value;
                this->lastEventIdBuffer = value;
            }
            else
            {
                this->currentEventId = std::nullopt;
            }
        }
        else if (field == QStringLiteral("retry"))
        {
            // If the field value consists only of ASCII digits, set the reconnection time
            static const QRegularExpression digits(QStringLiteral("^\\d+$"));
            if (digits.match(value).hasMatch())
            {
                bool ok = false;
                const int parsed = value.toInt(&ok, 10);
                if (ok)
                {
                    this->reconnectionTime = parsed;
                }
            }
        }

        // Ignore any other fields
    }

    /**
     * Dispatches the event based on the current buffer states.
     */
    // 对位 sseParser.ts:200 dispatchEvent()。
    void dispatchEvent()
    {
        // If the data buffer is empty, reset the buffers and return
        if (this->dataBuffer.isEmpty())
        {
            this->dataBuffer.clear();
            this->eventTypeBuffer.clear();
            return;
        }

        // If the data buffer's last character is a newline, remove it
        if (this->dataBuffer.endsWith(QLatin1Char('\n')))
        {
            this->dataBuffer.chop(1);
        }

        // Create and dispatch the event
        ISSEEvent event;
        event.type = this->eventTypeBuffer.isEmpty() ? QStringLiteral("message") : this->eventTypeBuffer;
        event.data = this->dataBuffer;

        // Add optional fields if they exist
        if (this->currentEventId.has_value())
        {
            event.id = this->currentEventId;
        }

        if (this->reconnectionTime.has_value())
        {
            event.retry = this->reconnectionTime;
        }

        // Dispatch the event
        this->onEventHandler(event);

        // Reset the data and event type buffers
        this->reset();
    }

    // 对位 sseParser.ts:52-59 解析器状态字段。
    QString dataBuffer;
    QString eventTypeBuffer;
    std::optional<QString> currentEventId;
    std::optional<QString> lastEventIdBuffer;
    std::optional<int> reconnectionTime;
    std::vector<QByteArray> buffer;
    bool endedOnCR = false;
    const SSEEventHandler onEventHandler;
};

} // namespace nextpilot::plotscope::base
