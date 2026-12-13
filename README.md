# شبیه‌ساز لینوکس (فاز اول)

یک ترمینال ساده شبیه لینوکس که همه‌چیز را فقط در حافظه نگه می‌دارد. یعنی به فایل‌های واقعی کامپیوتر دست نمی‌زند و با بستن برنامه همه‌چیز از بین می‌رود. با C++17 نوشته شده و از `system()` و `std::filesystem` استفاده نکرده‌ایم.

## کامپایل و اجرا

برنامه:

```bash
g++ -std=c++17 main.cpp Node.cpp FileSystem.cpp Command.cpp PwdCommand.cpp CdCommand.cpp LsCommand.cpp FileCommand.cpp MvCommand.cpp NanoCommand.cpp ExitCommand.cpp Wildcard.cpp CreativeCommands.cpp Shell.cpp -o linux_sim
./linux_sim
```

تست‌ها:

```bash
g++ -std=c++17 tests.cpp Node.cpp FileSystem.cpp Command.cpp PwdCommand.cpp CdCommand.cpp LsCommand.cpp FileCommand.cpp MvCommand.cpp NanoCommand.cpp ExitCommand.cpp Wildcard.cpp CreativeCommands.cpp Shell.cpp -o tests
./tests
```

اگر همه‌چیز درست باشد، آخر خروجی `0 failed` می‌بینید. (روی ویندوز به‌جای `./linux_sim` بنویسید `linux_sim.exe`.) اگر `make` دارید، دستورهای `make` و `make test` هم همین کار را می‌کنند، ولی لازم نیست.

گزینه‌های اجرای برنامه:

- `./linux_sim --no-banner` بنر ابتدای برنامه را خاموش می‌کند.
- `./linux_sim --color` پوشه‌ها را آبی و خطاها را قرمز می‌کند.

## دستورها

- `pwd`: آدرس پوشه فعلی
- `cd [مسیر]`: رفتن به یک پوشه (`.`، `..`، `~` و آدرس مطلق و نسبی)
- `ls [-l] [-a] [مسیر...]`: نمایش محتویات پوشه‌ها
- `file مسیر...`: نوع فایل
- `mv [-i -f -n -v] مبدأ... مقصد`: جابه‌جایی یا تغییر نام. فایل کپی نمی‌شود و فقط خود گره جابه‌جا می‌شود.
- `nano فایل`: ساخت یا تکمیل فایل. با `:wq` ذخیره می‌کند و با `:q` یا پایان ورودی بدون ذخیره خارج می‌شود.
- `exit`: خروج

الگوهای `*` و `?` و `[abc]` و `[!abc]` را خود پوسته قبل از اجرای دستور باز می‌کند.

## طراحی کد

نکته اصلی این است که هر فایل و پوشه یک «گره» است. هر پوشه نام فرزندانش را در یک `std::map` نگه می‌دارد و نام داخل خود گره ذخیره نمی‌شود. به همین دلیل `mv` فقط گره را از map یک پوشه برمی‌دارد و در map پوشه دیگر می‌گذارد.

```mermaid
classDiagram
    Node <|-- File
    Node <|-- Directory
    Directory o-- Node : children map
    FileSystem --> Directory : root, current, home
    Command <|-- PwdCommand
    Command <|-- CdCommand
    Command <|-- LsCommand
    Command <|-- FileCommand
    Command <|-- MvCommand
    Command <|-- NanoCommand
    Command <|-- ExitCommand
    Command <|-- TreeCommand
    Command <|-- HistoryCommand
    Command <|-- HelpCommand
    Command <|-- ClearCommand
    Shell *-- FileSystem
    Shell o-- Command : map نام به دستور
    Shell ..> WildcardExpander
    ShellError --|> runtime_error
    class Node {
        <<abstract>>
        -Directory* parent
        +getName()
        +isDirectory()
        +getSize()
    }
    class Command {
        <<abstract>>
        +getName()
        +getDescription()
        +execute(fs, args, in, out)
    }
```

- **وراثت و چندریختی:** `File` و `Directory` از `Node` ارث می‌برند و هر دستور یک کلاس جدا از `Command` است.
- **بدون زنجیره if:** `Shell` دستورها را در `std::map<std::string, std::shared_ptr<Command>>` نگه می‌دارد و دستور را با نامش پیدا می‌کند.
- **خطاها:** همه با `ShellError` (که از `std::runtime_error` ارث می‌برد) گزارش می‌شوند. حلقه برنامه آن را می‌گیرد، پیام را چاپ می‌کند و دوباره prompt را نشان می‌دهد.
- **ورودی و خروجی:** کلاس‌های سیستم‌فایل و دستورها مستقیم از `cin` و `cout` استفاده نمی‌کنند و فقط به `istream&` و `ostream&` ای که به آن‌ها داده می‌شود می‌نویسند و می‌خوانند. فقط `main()` آن‌ها را به `cin/cout/cerr` وصل می‌کند. برای همین تست‌ها با `stringstream` می‌توانند ورودی و خروجی را کنترل کنند.
- **حافظه:** فرزندان با `shared_ptr` و والد با اشاره‌گر خام نگه داشته می‌شوند. تست‌ها را با AddressSanitizer هم اجرا کرده‌ایم و نشتی نداشتند.

## قابلیت‌های خلاقانه

هیچ‌کدام خروجی پیش‌فرض دستورهای سند را عوض نمی‌کنند.

1. **`tree [پوشه]`:** درخت یک پوشه را با `|--` و `` `-- `` نشان می‌دهد. برای دیدن ساختار بدون چندبار `ls` ساختیم.
2. **`history`:** دستورهای واردشده در همین اجرا را شماره‌دار نشان می‌دهد.
3. **`help`:** دستورها را با توضیح یک‌خطی نشان می‌دهد. توضیح‌ها از خود کلاس هر `Command` می‌آیند، پس دستور جدید خودش به help اضافه می‌شود.
4. **`clear`:** صفحه را پاک می‌کند.
5. **`ls -r`:** فهرست را برعکس نشان می‌دهد.
6. **`--color`:** پوشه‌ها را آبی و خطاها را قرمز می‌کند. پیش‌فرض خاموش است.
7. **بنر شروع:** فقط در `main()` چاپ می‌شود و با `--no-banner` خاموش می‌شود.

برای هر کدام در `tests.cpp` حداقل یک تست نوشته‌ایم (تست‌هایی که اسمشان با `creative` شروع می‌شود).

## تقسیم کار

- **عضو A (`zeinab`):** طراحی سلسله‌مراتب گره‌ها (`Node`، `File`، `Directory`)، کلاس `FileSystem` (شامل وضعیت اولیه و پیدا کردن/حل کردن آدرس‌ها)، و دستورات `pwd`، `cd`، `ls` و `file`.
- **عضو B (`zahra`):** کلاس پایه `Command`، کلاس `Shell` (خواندن خط، توکنیزه کردن، گسترش `~`، مدیریت `Exception`، قالب `prompt` و گسترش `Wildcard`ها)، و دستورات `mv`، `nano` و `exit`.

## تست‌ها

۲۰ تابع تست و بیش از ۱۲۰ بررسی داریم که این موارد را می‌پوشانند: مسیریابی، `ls` با همه گزینه‌ها و چند آدرس، `file`، Wildcard (طبق جدول سند)، `mv` (تغییر نام، جابه‌جایی، همه پیام‌های خطا، گزینه‌های `-i -n -f -v` و اینکه کپی نمی‌شود)، `nano`، خطاها، `exit`، prompt و قابلیت‌های خلاقانه.
