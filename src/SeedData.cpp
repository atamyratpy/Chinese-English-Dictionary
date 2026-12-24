// SeedData.cpp
// Built-in Chinese-English starter dictionary.

#include "dictionary/SeedData.hpp"

using namespace std;

namespace dictionary {
namespace {

Sense makeSense(const string& partOfSpeech,
                const string& chinese,
                const string& example = "") {
    Sense sense;
    sense.partOfSpeech = partOfSpeech;
    sense.chinese = chinese;
    sense.example = example;
    return sense;
}

Entry makeEntry(const string& headword,
                const string& phonetic,
                vector<Sense> senses) {
    Entry entry;
    entry.headword = headword;
    entry.phonetic = phonetic;
    entry.senses = move(senses);
    return entry;
}

}  // namespace

vector<Entry> builtinEntries() {
    vector<Entry> entries;
    entries.reserve(50);

    entries.push_back(makeEntry("abandon", "/əˈbændən/",
                                {makeSense("v.", "放弃；抛弃 (fàngqì; pāoqì)", "They had to abandon the plan. | 他们不得不放弃这个计划。 (Tāmen bùdébù fàngqì zhège jìhuà.)")}));
    entries.push_back(makeEntry("ability", "/əˈbɪləti/",
                                {makeSense("n.", "能力；才能 (nénglì; cáinéng)", "She has the ability to solve hard problems. | 她有解决难题的能力。 (Tā yǒu jiějué nántí de nénglì.)")}));
    entries.push_back(makeEntry("absorb", "/əbˈzɔːb/",
                                {makeSense("v.", "吸收 (xīshōu)", "Plants absorb water through their roots. | 植物通过根部吸收水分。 (Zhíwù tōngguò gēnbù xīshōu shuǐfèn.)"),
                                 makeSense("v.", "吸引（注意力） (xīyǐn zhùyìlì)", "The book absorbed my attention. | 这本书吸引了我的注意力。 (Zhè běn shū xīyǐn le wǒ de zhùyìlì.)")}));
    entries.push_back(makeEntry("academic", "/ˌækəˈdemɪk/",
                                {makeSense("adj.", "学术的 (xuéshù de)", "Academic writing requires evidence. | 学术写作需要证据。 (Xuéshù xiězuò xūyào zhèngjù.)"),
                                 makeSense("n.", "学者 (xuézhě)", "The academic published a new paper. | 这位学者发表了一篇新论文。 (Zhè wèi xuézhě fābiǎo le yī piān xīn lùnwén.)")}));
    entries.push_back(makeEntry("accelerate", "/əkˈseləreɪt/",
                                {makeSense("v.", "加速；促进 (jiāsù; cùjìn)", "The car accelerated smoothly. | 汽车平稳地加速了。 (Qìchē píngwěn de jiāsù le.)")}));
    entries.push_back(makeEntry("access", "/ˈækses/",
                                {makeSense("n.", "使用权；通道 (shǐyòngquán; tōngdào)", "Students have free access to the library. | 学生可以免费使用图书馆。 (Xuéshēng kěyǐ miǎnfèi shǐyòng túshūguǎn.)"),
                                 makeSense("v.", "访问；存取 (fǎngwèn; cúnqǔ)", "The program accesses the file through a cache. | 该程序通过缓存访问文件。 (Gāi chéngxù tōngguò huǎncún fǎngwèn wénjiàn.)")}));
    entries.push_back(makeEntry("accurate", "/ˈækjərət/",
                                {makeSense("adj.", "准确的；精确的 (zhǔnquè de; jīngquè de)", "The measurement was accurate. | 测量结果是准确的。 (Cèliáng jiéguǒ shì zhǔnquè de.)")}));
    entries.push_back(makeEntry("achieve", "/əˈtʃiːv/",
                                {makeSense("v.", "实现；达到 (shíxiàn; dádào)", "He achieved his goal after two years. | 两年后他实现了自己的目标。 (Liǎng nián hòu tā shíxiàn le zìjǐ de mùbiāo.)")}));
    entries.push_back(makeEntry("adapt", "/əˈdæpt/",
                                {makeSense("v.", "适应 (shìyìng)", "Children adapt quickly to a new school. | 孩子们能很快适应新学校。 (Háizimen néng hěn kuài shìyìng xīn xuéxiào.)"),
                                 makeSense("v.", "改编 (gǎibiān)", "The novel was adapted for the screen. | 这部小说被改编成了电影。 (Zhè bù xiǎoshuō bèi gǎibiān chéng le diànyǐng.)")}));
    entries.push_back(makeEntry("adequate", "/ˈædɪkwət/",
                                {makeSense("adj.", "足够的；适当的 (zúgòu de; shìdàng de)", "The room has adequate light. | 这个房间光线充足。 (Zhège fángjiān guāngxiàn chōngzú.)")}));
    entries.push_back(makeEntry("adjust", "/əˈdʒʌst/",
                                {makeSense("v.", "调整 (tiáozhěng)", "Please adjust the seat before driving. | 开车前请调整座椅。 (Kāichē qián qǐng tiáozhěng zuòyǐ.)"),
                                 makeSense("v.", "适应 (shìyìng)", "It took a week to adjust to the time zone. | 适应时差花了一周时间。 (Shìyìng shíchā huā le yī zhōu shíjiān.)")}));
    entries.push_back(makeEntry("admire", "/ədˈmaɪə/",
                                {makeSense("v.", "钦佩；欣赏 (qīnpèi; xīnshǎng)", "I admire her patience. | 我钦佩她的耐心。 (Wǒ qīnpèi tā de nàixīn.)")}));
    entries.push_back(makeEntry("adopt", "/əˈdɒpt/",
                                {makeSense("v.", "采用 (cǎiyòng)", "The team adopted a new testing policy. | 团队采用了新的测试策略。 (Tuánduì cǎiyòng le xīn de cèshì cèlüè.)"),
                                 makeSense("v.", "收养 (shōuyǎng)", "They adopted a child from the village. | 他们从村里收养了一个孩子。 (Tāmen cóng cūnlǐ shōuyǎng le yī gè háizi.)")}));
    entries.push_back(makeEntry("advocate", "/ˈædvəkeɪt/",
                                {makeSense("v.", "提倡；主张 (tíchàng; zhǔzhāng)", "She advocates open access to data. | 她提倡开放数据访问。 (Tā tíchàng kāifàng shùjù fǎngwèn.)"),
                                 makeSense("n.", "拥护者 (yōnghùzhě)", "He is an advocate of green energy. | 他是绿色能源的拥护者。 (Tā shì lǜsè néngyuán de yōnghùzhě.)")}));
    entries.push_back(makeEntry("affect", "/əˈfekt/",
                                {makeSense("v.", "影响 (yǐngxiǎng)", "Noise can affect concentration. | 噪音会影响注意力。 (Zàoyīn huì yǐngxiǎng zhùyìlì.)")}));
    entries.push_back(makeEntry("afford", "/əˈfɔːd/",
                                {makeSense("v.", "买得起；承担得起 (mǎi de qǐ; chéngdān de qǐ)", "We cannot afford a longer delay. | 我们承担不起更久的延误。 (Wǒmen chéngdān bù qǐ gèng jiǔ de yánwù.)")}));
    entries.push_back(makeEntry("agriculture", "/ˈæɡrɪkʌltʃə/",
                                {makeSense("n.", "农业 (nóngyè)", "Agriculture remains important in this region. | 农业在该地区依然很重要。 (Nóngyè zài gāi dìqū yīrán hěn zhòngyào.)")}));
    entries.push_back(makeEntry("alternative", "/ɔːlˈtɜːnətɪv/",
                                {makeSense("n.", "替代方案 (tìdài fāng'àn)", "We need an alternative to plastic. | 我们需要塑料的替代方案。 (Wǒmen xūyào sùliào de tìdài fāng'àn.)"),
                                 makeSense("adj.", "可供选择的 (kěgōng xuǎnzé de)", "Alternative routes were blocked by snow. | 备选路线被雪堵住了。 (Bèixuǎn lùxiàn bèi xuě dǔzhù le.)")}));
    entries.push_back(makeEntry("ambiguous", "/æmˈbɪɡjuəs/",
                                {makeSense("adj.", "模棱两可的；含糊的 (móléng-liǎngkě de; hánhú de)", "The instruction was ambiguous. | 这条指令含糊不清。 (Zhè tiáo zhǐlìng hánhú bù qīng.)")}));
    entries.push_back(makeEntry("analyze", "/ˈænəlaɪz/",
                                {makeSense("v.", "分析 (fēnxī)", "The tool analyzes every log line. | 该工具会分析每一行日志。 (Gāi gōngjù huì fēnxī měi yī háng rìzhì.)")}));
    entries.push_back(makeEntry("ancient", "/ˈeɪnʃənt/",
                                {makeSense("adj.", "古代的；古老的 (gǔdài de; gǔlǎo de)", "Ancient bridges still stand here. | 古老的桥梁依然矗立在这里。 (Gǔlǎo de qiáoliáng yīrán chùlì zài zhèlǐ.)")}));
    entries.push_back(makeEntry("anticipate", "/ænˈtɪsɪpeɪt/",
                                {makeSense("v.", "预期；预料 (yùqī; yùliào)", "We anticipate a rise in demand. | 我们预期需求会上升。 (Wǒmen yùqī xūqiú huì shàngshēng.)")}));
    entries.push_back(makeEntry("apparent", "/əˈpærənt/",
                                {makeSense("adj.", "明显的 (míngxiǎn de)", "The cause of the error was apparent. | 错误的原因很明显。 (Cuòwù de yuányīn hěn míngxiǎn.)"),
                                 makeSense("adj.", "表面上的 (biǎomiàn shàng de)", "His apparent calm hid a real worry. | 他表面上的平静掩盖了内心的担忧。 (Tā biǎomiàn shàng de píngjìng yǎngài le nèixīn de dānyōu.)")}));
    entries.push_back(makeEntry("appeal", "/əˈpiːl/",
                                {makeSense("v.", "吸引；呼吁 (xīyǐn; hūyù)", "The design appeals to young users. | 这个设计很吸引年轻用户。 (Zhège shèjì hěn xīyǐn niánqīng yònghù.)"),
                                 makeSense("n.", "吸引力 (xīyǐnlì)", "The old town has a special appeal. | 这座古镇有着独特的魅力。 (Zhè zuò gǔzhèn yǒuzhe dútè de mèilì.)")}));
    entries.push_back(makeEntry("appreciate", "/əˈpriːʃieɪt/",
                                {makeSense("v.", "感激 (gǎnjī)", "I appreciate your honest feedback. | 我很感激你坦诚的反馈。 (Wǒ hěn gǎnjī nǐ tǎnchéng de fǎnkuì.)"),
                                 makeSense("v.", "欣赏；理解 (xīnshǎng; lǐjiě)", "You need time to appreciate the music. | 你需要时间去欣赏这首音乐。 (Nǐ xūyào shíjiān qù xīnshǎng zhè shǒu yīnyuè.)")}));
    entries.push_back(makeEntry("approach", "/əˈprəʊtʃ/",
                                {makeSense("n.", "方法；途径 (fāngfǎ; tújìng)", "This approach reduces memory use. | 这种方法能减少内存使用。 (Zhè zhǒng fāngfǎ néng jiǎnshǎo nèicún shǐyòng.)"),
                                 makeSense("v.", "接近 (jiējìn)", "Winter is approaching. | 冬天正在临近。 (Dōngtiān zhèngzài línjìn.)")}));
    entries.push_back(makeEntry("appropriate", "/əˈprəʊpriət/",
                                {makeSense("adj.", "合适的；恰当的 (héshì de; qiàdàng de)", "Choose an appropriate data structure. | 请选择合适的数据结构。 (Qǐng xuǎnzé héshì de shùjù jiégòu.)")}));
    entries.push_back(makeEntry("approve", "/əˈpruːv/",
                                {makeSense("v.", "批准 (pīzhǔn)", "The committee approved the budget. | 委员会批准了预算。 (Wěiyuánhuì pīzhǔn le yùsuàn.)"),
                                 makeSense("v.", "赞成 (zànchéng)", "Most parents approve of the change. | 大多数家长赞成这项改变。 (Dàduōshù jiāzhǎng zànchéng zhè xiàng gǎibiàn.)")}));
    entries.push_back(makeEntry("arbitrary", "/ˈɑːbɪtrəri/",
                                {makeSense("adj.", "任意的；专断的 (rènyì de; zhuānduàn de)", "The limit is an arbitrary number. | 这个限制是一个任意数字。 (Zhège xiànzhì shì yī gè rènyì shùzì.)")}));
    entries.push_back(makeEntry("architecture", "/ˈɑːkɪtektʃə/",
                                {makeSense("n.", "建筑学；建筑风格 (jiànzhùxué; jiànzhù fēnggé)", "The museum is famous for its architecture. | 这座博物馆以其建筑风格闻名。 (Zhè zuò bówùguǎn yǐ qí jiànzhù fēnggé wénmíng.)"),
                                 makeSense("n.", "架构 (jiàgòu)", "The system architecture has three layers. | 该系统架构有三层。 (Gāi xìtǒng jiàgòu yǒu sān céng.)")}));
    entries.push_back(makeEntry("argue", "/ˈɑːɡjuː/",
                                {makeSense("v.", "争论 (zhēnglùn)", "They argue about small details. | 他们为小细节争论。 (Tāmen wèi xiǎo xìjié zhēnglùn.)"),
                                 makeSense("v.", "主张；论证 (zhǔzhāng; lùnzhèng)", "The paper argues for a simpler model. | 这篇论文主张采用更简单的模型。 (Zhè piān lùnwén zhǔzhāng cǎiyòng gèng jiǎndān de móxíng.)")}));
    entries.push_back(makeEntry("artificial", "/ˌɑːtɪˈfɪʃl/",
                                {makeSense("adj.", "人工的；人造的 (réngōng de; rénzào de)", "Artificial light confused the birds. | 人造光迷惑了鸟儿。 (Rénzào guāng míhuò le niǎo'er.)")}));
    entries.push_back(makeEntry("assemble", "/əˈsembl/",
                                {makeSense("v.", "组装 (zǔzhuāng)", "Assemble the frame before painting it. | 刷漆前先组装好框架。 (Shuāqī qián xiān zǔzhuāng hǎo kuàngjià.)"),
                                 makeSense("v.", "集合 (jíhé)", "The students assembled in the hall. | 学生们在大厅集合。 (Xuéshēngmen zài dàtīng jíhé.)")}));
    entries.push_back(makeEntry("assess", "/əˈses/",
                                {makeSense("v.", "评估；评定 (pínggū; píngdìng)", "The teacher assesses each project. | 老师评估每一个项目。 (Lǎoshī pínggū měi yī gè xiàngmù.)")}));
    entries.push_back(makeEntry("assign", "/əˈsaɪn/",
                                {makeSense("v.", "分配；指派 (fēnpèi; zhǐpài)", "Assign one task to each group. | 给每个小组分配一项任务。 (Gěi měi gè xiǎozǔ fēnpèi yī xiàng rènwu.)")}));
    entries.push_back(makeEntry("assist", "/əˈsɪst/",
                                {makeSense("v.", "帮助；协助 (bāngzhù; xiézhù)", "The tool assists with manual editing. | 该工具协助进行手动编辑。 (Gāi gōngjù xiézhù jìnxíng shǒudòng biānjí.)")}));
    entries.push_back(makeEntry("assume", "/əˈsjuːm/",
                                {makeSense("v.", "假定；认为 (jiǎdìng; rènwéi)", "Do not assume the input is valid. | 不要假定输入是有效的。 (Bùyào jiǎdìng shūrù shì yǒuxiào de.)"),
                                 makeSense("v.", "承担 (chéngdān)", "She assumed responsibility for the team. | 她承担起了团队的责任。 (Tā chéngdān qǐ le tuánduì de zérèn.)")}));
    entries.push_back(makeEntry("assure", "/əˈʃʊə/",
                                {makeSense("v.", "保证；使确信 (bǎozhèng; shǐ quèxìn)", "The tests assure the quality of the build. | 这些测试保证了构建的质量。 (Zhèxiē cèshì bǎozhèng le gòujiàn de zhìliàng.)")}));
    entries.push_back(makeEntry("attach", "/əˈtætʃ/",
                                {makeSense("v.", "附上；连接 (fùshàng; liánjiē)", "Attach the file to the message. | 把文件附在消息里。 (Bǎ wénjiàn fù zài xiāoxi lǐ.)")}));
    entries.push_back(makeEntry("attain", "/əˈteɪn/",
                                {makeSense("v.", "达到；获得 (dádào; huòdé)", "The team attained a high accuracy. | 团队达到了很高的准确率。 (Tuánduì dádào le hěn gāo de zhǔnquè lǜ.)")}));
    entries.push_back(makeEntry("attitude", "/ˈætɪtjuːd/",
                                {makeSense("n.", "态度 (tàidù)", "A positive attitude helps learning. | 积极的态度有助于学习。 (Jījí de tàidù yǒuzhùyú xuéxí.)")}));
    entries.push_back(makeEntry("attract", "/əˈtrækt/",
                                {makeSense("v.", "吸引 (xīyǐn)", "Bright colours attract children. | 鲜艳的颜色吸引孩子。 (Xiānyàn de yánsè xīyǐn háizi.)")}));
    entries.push_back(makeEntry("authority", "/ɔːˈθɒrəti/",
                                {makeSense("n.", "权威 (quánwēi)", "She is an authority on ancient maps. | 她是古地图方面的权威。 (Tā shì gǔ dìtú fāngmiàn de quánwēi.)"),
                                 makeSense("n.", "当局 (dāngjú)", "The local authority approved the plan. | 地方当局批准了该计划。 (Dìfāng dāngjú pīzhǔn le gāi jìhuà.)")}));
    entries.push_back(makeEntry("available", "/əˈveɪləbl/",
                                {makeSense("adj.", "可获得的 (kě huòdé de)", "The data is available on request. | 这些数据可根据请求获取。 (Zhèxiē shùjù kě gēnjù qǐngqiú huòqǔ.)"),
                                 makeSense("adj.", "有空的 (yǒukòng de)", "The doctor is available this morning. | 医生今天上午有空。 (Yīshēng jīntiān shàngwǔ yǒukòng.)")}));
    entries.push_back(makeEntry("aware", "/əˈweə/",
                                {makeSense("adj.", "意识到的；知道的 (yìshí dào de; zhīdào de)", "Are you aware of the risk. | 你意识到这个风险了吗？ (Nǐ yìshí dào zhège fēngxiǎn le ma?)")}));
    entries.push_back(makeEntry("balance", "/ˈbæləns/",
                                {makeSense("n.", "平衡 (pínghéng)", "The project needs a balance between speed and cost. | 该项目需要在速度和成本之间取得平衡。 (Gāi xiàngmù xūyào zài sùdù hé chéngběn zhījiān qǔdé pínghéng.)"),
                                 makeSense("v.", "使平衡 (shǐ pínghéng)", "Balance the load across two servers. | 在两台服务器之间均衡负载。 (Zài liǎng tái fúwùqì zhījiān jūnhéng fùzài.)")}));
    entries.push_back(makeEntry("benefit", "/ˈbenɪfɪt/",
                                {makeSense("n.", "好处；益处 (hǎochu; yìchù)", "The cache brings a clear benefit. | 缓存带来了明显的好处。 (Huǎncún dàilái le míngxiǎn de hǎochu.)"),
                                 makeSense("v.", "受益 (shòuyì)", "Users benefit from shorter waits. | 用户从更短的等待时间中受益。 (Yònghù cóng gèng duǎn de děngdài shíjiān zhōng shòuyì.)")}));
    entries.push_back(makeEntry("brief", "/briːf/",
                                {makeSense("adj.", "简短的 (jiǎnduǎn de)", "Give a brief summary of the result. | 简要总结一下结果。 (Jiǎnyào zǒngjié yīxià jiéguǒ.)"),
                                 makeSense("v.", "向……简要介绍 (xiàng... jiǎnyào jièshào)", "Brief the team before the release. | 发布前向团队简要介绍情况。 (Fābù qián xiàng tuánduì jiǎnyào jièshào qíngkuàng.)")}));
    entries.push_back(makeEntry("calculate", "/ˈkælkjuleɪt/",
                                {makeSense("v.", "计算 (jìsuàn)", "Calculate the average search time. | 计算平均搜索时间。 (Jìsuàn píngjūn sōusuǒ shíjiān.)")}));
    entries.push_back(makeEntry("challenge", "/ˈtʃælɪndʒ/",
                                {makeSense("n.", "挑战 (tiǎozhàn)", "Memory safety is a real challenge. | 内存安全是一个真正的挑战。 (Nèicún ānquán shì yī gè zhēnzhèng de tiǎozhàn.)"),
                                 makeSense("v.", "质疑 (zhìyí)", "The result challenges the old assumption. | 这一结果质疑了旧的假设。 (Zhè yī jiéguǒ zhìyí le jiù de jiǎshè.)")}));

    return entries;
}

}  // namespace dictionary
