// WP-2040: the JUCE-free listing and atomic application of built-in instrument parameters.
namespace
{
lynx::ChannelDef remoteInstrumentParamsFixture()
{
    lynx::ChannelDef channel;
    channel.name = "BooBass";
    channel.instrument = lynx::InstrumentKind::boobass;
    channel.modelParams = { 0.0f, 32767.0f, 65535.0f };
    return channel;
}
}

TEST (remote_instrument_params_listing)
{
    const auto channel = remoteInstrumentParamsFixture();
    const auto listed = lynx::modelparams::parameters (channel);
    CHECK (listed.size() == 3);
    CHECK (listed[0].index == 0 && listed[0].name == "Bass");
    CHECK (listed[1].index == 1 && listed[1].name == "Mid");
    CHECK (listed[1].minimum == 0.0f && listed[1].maximum == 1.0f);
    CHECK (listed[1].nativeMinimum == 0.0f && listed[1].nativeMaximum == 65535.0f);
    CHECK (std::abs (listed[1].value - 32767.0f / 65535.0f) < 0.000001f);
    CHECK (listed[1].nativeValue == 32767.0f && listed[1].displayValue == "50%");
}

TEST (remote_instrument_params_set_then_read_back)
{
    auto channel = remoteInstrumentParamsFixture();
    const auto expected = lynx::modelparams::value01 (channel, 1).value();
    CHECK (lynx::modelparams::applyChanges (channel, { { 1, 0.25f, expected } }));
    const auto value = lynx::modelparams::value01 (channel, 1);
    CHECK (value && std::abs (*value - 0.25f) < 0.001f);
    const auto listed = lynx::modelparams::parameters (channel);
    CHECK (listed[1].nativeValue >= 16383.0f && listed[1].nativeValue <= 16385.0f);
    CHECK (listed[1].displayValue == "25%");
}

TEST (remote_instrument_params_unknown_index)
{
    auto channel = remoteInstrumentParamsFixture();
    const auto before = channel.modelParams;
    CHECK (! lynx::modelparams::applyChanges (channel, { { 99, 0.5f, 0.0f } }));
    CHECK (channel.modelParams == before);
}

TEST (remote_instrument_params_without_table)
{
    lynx::ChannelDef channel;
    channel.instrument = lynx::InstrumentKind::synth;
    channel.modelParams = { 1.0f, 2.0f };
    const auto before = channel.modelParams;
    CHECK (lynx::modelparams::parameters (channel).empty());
    CHECK (! lynx::modelparams::applyChanges (channel, { { 0, 0.5f, 0.5f } }));
    CHECK (channel.modelParams == before);
}

TEST (remote_instrument_params_multiple_changes_all_or_nothing)
{
    auto channel = remoteInstrumentParamsFixture();
    const auto first = lynx::modelparams::value01 (channel, 0).value();
    const auto last = lynx::modelparams::value01 (channel, 2).value();
    CHECK (lynx::modelparams::applyChanges (channel, { { 0, 0.25f, first }, { 2, 0.75f, last } }));
    CHECK (std::abs (lynx::modelparams::value01 (channel, 0).value() - 0.25f) < 0.001f);
    CHECK (std::abs (lynx::modelparams::value01 (channel, 2).value() - 0.75f) < 0.001f);

    const auto before = channel.modelParams;
    const auto current = lynx::modelparams::value01 (channel, 0).value();
    CHECK (! lynx::modelparams::applyChanges (channel, { { 0, 0.5f, current }, { 99, 0.5f, 0.0f } }));
    CHECK (channel.modelParams == before);
    CHECK (! lynx::modelparams::applyChanges (channel, { { 0, 0.5f, 0.0f } }));
    CHECK (channel.modelParams == before);
}
