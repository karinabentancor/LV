#include "MainComponent.h"

namespace Colours2
{
    const juce::Colour bg      { 0xff08080d };
    const juce::Colour panel   { 0xff101018 };
    const juce::Colour panel2  { 0xff15151f };
    const juce::Colour line    { 0xff2a2a38 };
    const juce::Colour text    { 0xfff2f2f5 };
    const juce::Colour textDim { 0xff8b8b9c };
    const juce::Colour magenta { 0xffff2fd6 };
    const juce::Colour cyan    { 0xff00f0ff };
    const juce::Colour lime    { 0xffc8ff00 };
    const juce::Colour orange  { 0xffff7a1a };
    const juce::Colour purple  { 0xffb026ff };
    const juce::Colour blue    { 0xff2979ff };

    const juce::Colour palette[] { magenta, cyan, lime, orange, purple, blue };
}

MainComponent::MainComponent()
{
    setLookAndFeel(&lookAndFeel);

    formatManager.registerBasicFormats();
    audioSourcePlayer.setSource(&transportSource);
    deviceManager.initialiseWithDefaultDevices(0, 2);
    deviceManager.addAudioCallback(&audioSourcePlayer);

    rootFolder = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    directoryList = std::make_unique<juce::DirectoryContentsList>(nullptr, fileScanThread);
    directoryList->setDirectory(rootFolder, true, true);
    fileScanThread.startThread();

    fileTree = std::make_unique<juce::FileTreeComponent>(*directoryList);
    fileTree->addListener(this);
    fileTree->setColour(juce::FileTreeComponent::backgroundColourId, Colours2::panel);
    addAndMakeVisible(*fileTree);

    searchBox.setTextToShowWhenEmpty("Search track or folder...", Colours2::textDim);
    searchBox.setColour(juce::TextEditor::backgroundColourId, Colours2::panel2);
    searchBox.setColour(juce::TextEditor::textColourId, Colours2::text);
    searchBox.setColour(juce::TextEditor::outlineColourId, Colours2::line);
    searchBox.onTextChange = [this] { filterFiles(searchBox.getText()); };
    addAndMakeVisible(searchBox);

    padViewport.setViewedComponent(&padContainer, false);
    padViewport.setScrollBarsShown(true, false);
    addAndMakeVisible(padViewport);

    selectedTrackLabel.setText("No track selected", juce::dontSendNotification);
    selectedTrackLabel.setColour(juce::Label::textColourId, Colours2::cyan);
    selectedTrackLabel.setFont(juce::Font("Consolas", 15.0f, juce::Font::bold));
    addAndMakeVisible(selectedTrackLabel);

    auto setupSlider = [this](juce::Slider& s, double minV, double maxV, double def)
    {
        s.setRange(minV, maxV);
        s.setValue(def);
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 18);
        s.setColour(juce::Slider::trackColourId, Colours2::magenta);
        s.setColour(juce::Slider::thumbColourId, Colours2::magenta);
        addAndMakeVisible(s);
    };
    setupSlider(volumeSlider, -24.0, 6.0, -3.0);
    setupSlider(fadeInSlider, 0.0, 5.0, 0.2);
    setupSlider(fadeOutSlider, 0.0, 5.0, 0.8);
    volumeSlider.onValueChange = [this]
    {
        transportSource.setGain(juce::Decibels::decibelsToGain((float) volumeSlider.getValue()));
    };

    loopToggle.setColour(juce::ToggleButton::textColourId, Colours2::textDim);
    loopToggle.setColour(juce::ToggleButton::tickColourId, Colours2::lime);
    addAndMakeVisible(loopToggle);

    stopButton.onClick = [this]
    {
        transportSource.stop();
        if (currentlyPlayingPad != nullptr)
        {
            currentlyPlayingPad->setColour(juce::TextButton::buttonColourId, Colours2::panel2);
            currentlyPlayingPad = nullptr;
        }
    };
    addAndMakeVisible(stopButton);

    compactBtn.setButtonText(juce::String::fromUTF8("\xe2\x96\xa6"));
    mediumBtn.setButtonText(juce::String::fromUTF8("\xe2\x96\xa4"));
    largeBtn.setButtonText(juce::String::fromUTF8("\xe2\x96\xa2"));

    for (auto* b : { &compactBtn, &mediumBtn, &largeBtn })
    {
        b->setColour(juce::TextButton::buttonColourId, Colours2::panel2);
        b->setColour(juce::TextButton::textColourOnId, Colours2::cyan);
        b->setColour(juce::TextButton::textColourOffId, Colours2::textDim);
        addAndMakeVisible(*b);
    }

    compactBtn.onClick = [this] { setDensity(0); };
    mediumBtn.onClick  = [this] { setDensity(1); };
    largeBtn.onClick   = [this] { setDensity(2); };

    for (int i = 0; i < numPads; ++i)
    {
        auto* pad = new TrackPad(i, i % 6);
        pad->setButtonText("TRACK " + juce::String(i + 1));
        pad->setColour(juce::TextButton::buttonColourId, Colours2::panel2);
        pad->setColour(juce::TextButton::textColourOnId, Colours2::palette[i]);
        pad->setColour(juce::TextButton::textColourOffId, Colours2::palette[i]);
        pad->onClick = [this, pad] { playPad(*pad); };
        pads.add(pad);
        padContainer.addAndMakeVisible(pad);
    }

    addAndMakeVisible(padContainer);

    setDensity(2);
    setSize(1100, 700);
    startTimerHz(15);
}

MainComponent::~MainComponent()
{
    setLookAndFeel(nullptr);
    deviceManager.removeAudioCallback(&audioSourcePlayer);
    audioSourcePlayer.setSource(nullptr);
    fileScanThread.stopThread(2000);
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colours2::bg);

    g.setColour(Colours2::line);
    g.drawLine(0, 56, (float) getWidth(), 56, 1.0f);
    g.drawLine(270, 56, 270, (float) getHeight(), 1.0f);
    g.drawLine((float) getWidth() - 260, 56, (float) getWidth() - 260, (float) getHeight(), 1.0f);

    g.setColour(Colours2::lime);
    g.setFont(juce::Font("Consolas", 16.0f, juce::Font::bold));
    g.drawText("LIVECUE", 14, 12, 150, 32, juce::Justification::centredLeft);
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    auto top = area.removeFromTop(56).reduced(12, 10);
    top.removeFromLeft(120);
    compactBtn.setBounds(top.removeFromLeft(44));
    top.removeFromLeft(6);
    mediumBtn.setBounds(top.removeFromLeft(44));
    top.removeFromLeft(6);
    largeBtn.setBounds(top.removeFromLeft(44));

    auto sidebar = area.removeFromLeft(270).reduced(12);
    searchBox.setBounds(sidebar.removeFromTop(32));
    sidebar.removeFromTop(8);
    fileTree->setBounds(sidebar);

    auto editor = area.removeFromRight(260).reduced(14);
    selectedTrackLabel.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(10);
    volumeSlider.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(8);
    fadeInSlider.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(8);
    fadeOutSlider.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(10);
    loopToggle.setBounds(editor.removeFromTop(24));
    editor.removeFromTop(10);
    stopButton.setBounds(editor.removeFromTop(30));

    padViewport.setBounds(area.reduced(12));
    rebuildPadLayout();
}

void MainComponent::setDensity(int newDensity)
{
    density = newDensity;
    compactBtn.setToggleState(density == 0, juce::dontSendNotification);
    mediumBtn.setToggleState(density == 1, juce::dontSendNotification);
    largeBtn.setToggleState(density == 2, juce::dontSendNotification);
    rebuildPadLayout();
}

void MainComponent::fileDoubleClicked(const juce::File& file)
{
    if (!file.hasFileExtension("wav;aif;aiff;mp3;flac;ogg"))
        return;

    if (armedPad != nullptr)
    {
        assignFileToPad(*armedPad, file);
        armedPad = nullptr;
        return;
    }

    for (auto* pad : pads)
    {
        if (!pad->assigned)
        {
            assignFileToPad(*pad, file);
            return;
        }
    }
}

void MainComponent::assignFileToPad(TrackPad& pad, const juce::File& file)
{
    pad.file = file;
    pad.assigned = true;
    pad.armed = false;
    pad.setButtonText(file.getFileNameWithoutExtension());
    pad.setColour(juce::TextButton::buttonColourId, Colours2::panel2);
}

void MainComponent::rebuildPadLayout()
{
    int cols = density == 0 ? 6 : (density == 1 ? 4 : 3);
    int padH = density == 0 ? 90 : (density == 1 ? 140 : 200);
    int gap  = 14;

    int w = padViewport.getWidth() - padViewport.getScrollBarThickness() - gap;
    if (w <= 0) w = 600;
    int cellW = (w - gap * (cols - 1)) / juce::jmax(1, cols);

    int x = 0, y = 0, col = 0;
    for (auto* pad : pads)
    {
        pad->setBounds(x, y, cellW, padH);
        col++;
        if (col >= cols) { col = 0; x = 0; y += padH + gap; }
        else x += cellW + gap;
    }
    int rows = (pads.size() + cols - 1) / cols;
    padContainer.setSize(w, juce::jmax(padViewport.getHeight(), rows * (padH + gap)));
}

void MainComponent::filterFiles(const juce::String& search)
{
    if (search.isEmpty())
    {
        fileFilter.reset();
        directoryList->setFileFilter(nullptr);
    }
    else
    {
        fileFilter = std::make_unique<juce::WildcardFileFilter>("*" + search + "*", "*", "search");
        directoryList->setFileFilter(fileFilter.get());
    }

    directoryList->setDirectory(rootFolder, true, true);
}

void MainComponent::playPad(TrackPad& pad)
{
    if (!pad.assigned)
    {
        if (armedPad != nullptr)
            armedPad->setColour(juce::TextButton::buttonColourId, Colours2::panel2);

        armedPad = &pad;
        pad.setColour(juce::TextButton::buttonColourId, Colours2::line);
        return;
    }

    auto* reader = formatManager.createReaderFor(pad.file);
    if (reader == nullptr) return;

    auto newSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    transportSource.stop();
    transportSource.setSource(newSource.get(), 0, nullptr, reader->sampleRate);
    readerSource = std::move(newSource);
    transportSource.setLooping(loopToggle.getToggleState());
    transportSource.setPosition(0.0);
    transportSource.start();

    if (currentlyPlayingPad != nullptr)
        currentlyPlayingPad->setColour(juce::TextButton::buttonColourId, Colours2::panel2);

    pad.setColour(juce::TextButton::buttonColourId, Colours2::panel);
    currentlyPlayingPad = &pad;
    selectedTrackLabel.setText(pad.file.getFileNameWithoutExtension(), juce::dontSendNotification);
}

void MainComponent::timerCallback()
{
}