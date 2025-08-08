#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QStandardPaths>
#include <QDir>
#include <QCheckBox>
#include <QMap>

// A structure to hold all the info for a custom part
struct CustomPart {
    QString fileName;
    QString displayName;
    QString toaTag; // e.g., "Jaller", "Kongu", "Wildcard"
};

// A simple structure to hold the start offset and the default DDS file for a Toa
struct DefaultPatch {
    quint32 startOffset;
    QString ddsFileName;
};

// NEW: A structure to hold all data for a single Toa
struct ToaData {
    QString name;
    QString color;
    QString headFile;
    quint32 bodyOffset;
};

class MainWindow : public QWidget {
public:
    MainWindow(QWidget *parent = nullptr);

private slots:
    void browseForGameDirectory();
    void saveChanges();
    void updatePartDropdowns();
    void onResetToDefaultsClicked();
    void markUnsavedChanges();

private:
    void setupUI();
    void loadPartLists();

    // UI Elements
    QLineEdit* gameDirLineEdit;
    QComboBox* toaSelectDropdown;
    QComboBox* bodySelectDropdown;
    QComboBox* headSelectDropdown;
    QCheckBox* showAllCheckBox;
    QCheckBox* showWildcardCheckBox;
    QCheckBox* applyToAllCheckBox; // NEW: Apply to All checkbox
    QPushButton* saveButton;
    QPushButton* resetButton;
    QLabel* unsavedChangesLabel;

    // Data lists to hold all parts
    QList<CustomPart> allHeads;
    QList<CustomPart> allBodies;

    // State management
    bool isResetPending = false;
};

MainWindow::MainWindow(QWidget *parent) : QWidget(parent) {
    setupUI();
    setWindowTitle("Bionicle Heroes Toa Customizer");

    loadPartLists();
    updatePartDropdowns();

    // Connect signals
    connect(toaSelectDropdown, &QComboBox::currentIndexChanged, this, &MainWindow::updatePartDropdowns);
    connect(showAllCheckBox, &QCheckBox::stateChanged, this, &MainWindow::updatePartDropdowns);
    connect(showWildcardCheckBox, &QCheckBox::stateChanged, this, &MainWindow::updatePartDropdowns);
    connect(bodySelectDropdown, &QComboBox::currentIndexChanged, this, &MainWindow::markUnsavedChanges);
    connect(headSelectDropdown, &QComboBox::currentIndexChanged, this, &MainWindow::markUnsavedChanges);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::onResetToDefaultsClicked);
}

void MainWindow::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    setFixedSize(450, 410); // Increased height for new checkbox

    // --- Game Directory Selection ---
    QHBoxLayout *dirLayout = new QHBoxLayout();
    dirLayout->addWidget(new QLabel("Bionicle Heroes Directory:"));
    gameDirLineEdit = new QLineEdit();
    gameDirLineEdit->setPlaceholderText("Select your game folder...");
    QPushButton *browseButton = new QPushButton("Browse...");
    dirLayout->addWidget(gameDirLineEdit);
    dirLayout->addWidget(browseButton);
    mainLayout->addLayout(dirLayout);

    // --- Toa Selection ---
    mainLayout->addWidget(new QLabel("1. Select Toa to Replace:"));
    toaSelectDropdown = new QComboBox();
    toaSelectDropdown->addItems({"Jaller (Fire)", "Hahli (Water)", "Kongu (Air)", "Nuparu (Earth)", "Hewkii (Stone)", "Matoro (Ice)"});
    mainLayout->addWidget(toaSelectDropdown);

    // --- Part Filtering ---
    showAllCheckBox = new QCheckBox("Show all parts (ignore Toa tags)");
    mainLayout->addWidget(showAllCheckBox);

    showWildcardCheckBox = new QCheckBox("Show Wildcard Toa (Voriki, Takanuva, etc.)");
    mainLayout->addWidget(showWildcardCheckBox);

    // NEW: Apply to All Checkbox
    applyToAllCheckBox = new QCheckBox("Apply to all six Toa");
    mainLayout->addWidget(applyToAllCheckBox);


    // --- Part Selection ---
    mainLayout->addWidget(new QLabel("2. Select Body File:"));
    bodySelectDropdown = new QComboBox();
    mainLayout->addWidget(bodySelectDropdown);

    mainLayout->addWidget(new QLabel("3. Select Head File:"));
    headSelectDropdown = new QComboBox();
    mainLayout->addWidget(headSelectDropdown);

    mainLayout->addStretch();

    // --- Unsaved Changes Label ---
    unsavedChangesLabel = new QLabel("Unsaved Changes!");
    unsavedChangesLabel->setStyleSheet("QLabel { color : red; }");
    unsavedChangesLabel->setVisible(false);
    mainLayout->addWidget(unsavedChangesLabel, 0, Qt::AlignHCenter);


    // --- Save and Reset Buttons ---
    QHBoxLayout* bottomButtonLayout = new QHBoxLayout();
    resetButton = new QPushButton("Reset to Defaults");
    saveButton = new QPushButton("Save Customization");
    bottomButtonLayout->addWidget(resetButton);
    bottomButtonLayout->addWidget(saveButton);
    mainLayout->addLayout(bottomButtonLayout);


    connect(browseButton, &QPushButton::clicked, this, &MainWindow::browseForGameDirectory);
    connect(saveButton, &QPushButton::clicked, this, &MainWindow::saveChanges);
}

void MainWindow::loadPartLists() {
    auto loadFile = [&](QList<CustomPart>& list, const QString& path) {
        QFile configFile(QCoreApplication::applicationDirPath() + "/" + path);
        if (!configFile.open(QIODevice::ReadOnly | QIODevice::Text)) return;

        QTextStream in(&configFile);
        while (!in.atEnd()) {
            QStringList parts = in.readLine().split(',');
            if (parts.size() == 3) {
                CustomPart part;
                part.fileName = parts[0].trimmed();
                part.displayName = parts[1].trimmed();
                part.toaTag = parts[2].trimmed();
                list.append(part);
            }
        }
    };

    loadFile(allHeads, "Heads/heads.txt");
    loadFile(allBodies, "Bodies/bodies.txt");
}

void MainWindow::updatePartDropdowns() {
    QString currentToa = toaSelectDropdown->currentText().split(" ")[0];
    bool showAll = showAllCheckBox->isChecked();
    bool showWildcard = showWildcardCheckBox->isChecked();

    isResetPending = false;
    unsavedChangesLabel->setVisible(false);

    headSelectDropdown->clear();
    bodySelectDropdown->clear();

    headSelectDropdown->addItem("<Keep Existing Head>", QVariant("__NO_REPLACEMENT__"));
    bodySelectDropdown->addItem("<Keep Existing Body>", QVariant("__NO_REPLACEMENT__"));

    auto populate = [&](QComboBox* dropdown, const QList<CustomPart>& partList) {
        for (const CustomPart& part : partList) {
            bool isMatch = (part.toaTag == currentToa);
            bool isWildcard = (part.toaTag == "Wildcard");

            if (showAll || isMatch || (showWildcard && isWildcard)) {
                dropdown->addItem(part.displayName, QVariant(part.fileName));
            }
        }
    };

    populate(headSelectDropdown, allHeads);
    populate(bodySelectDropdown, allBodies);
}

void MainWindow::browseForGameDirectory() {
    QString directory = QFileDialog::getExistingDirectory(this, "Select Bionicle Heroes Game Directory");
    if (!directory.isEmpty()) {
        if (QFile::exists(directory + "/bionicle.exe")) {
            gameDirLineEdit->setText(QDir::toNativeSeparators(directory));
        } else {
            QMessageBox::warning(this, "Invalid Directory", "Could not find bionicle.exe in the selected folder.");
        }
    }
}

void MainWindow::onResetToDefaultsClicked()
{
    isResetPending = true;
    bodySelectDropdown->setCurrentIndex(0);
    headSelectDropdown->setCurrentIndex(0);
    unsavedChangesLabel->setVisible(true);
    QMessageBox::information(this, "Reset Queued", "Default files are now queued to be restored. Click 'Save Customization' to apply the changes.");
}

void MainWindow::markUnsavedChanges()
{
    isResetPending = false;
    if(headSelectDropdown->currentIndex() == 0 && bodySelectDropdown->currentIndex() == 0) {
        unsavedChangesLabel->setVisible(false);
    } else {
        unsavedChangesLabel->setVisible(true);
    }
}


void MainWindow::saveChanges() {
    if (!gameDirLineEdit || !bodySelectDropdown || !toaSelectDropdown || !headSelectDropdown) {
        QMessageBox::critical(this, "Fatal Error", "A UI component failed to initialize. Please restart the tool.");
        return;
    }

    QString gameDir = gameDirLineEdit->text();
    if (gameDir.isEmpty() || !QFile::exists(gameDir + "/bionicle.exe")) {
        QMessageBox::critical(this, "Error", "Please select a valid Bionicle Heroes game directory first.");
        return;
    }

    if(isResetPending) {
        // --- RESET LOGIC ---
        bool bodyRestored = true;

        QString nupPath = gameDir + "/toys/toa/toa_materials.nup";
        QFile nupFile(nupPath);
        if (!nupFile.open(QIODevice::ReadOnly)) {
            QMessageBox::critical(this, "File Error", "Could not read original " + nupPath);
            return;
        }
        QByteArray nupData = nupFile.readAll();
        nupFile.close();

        QMap<QString, DefaultPatch> defaultPatches;
        defaultPatches["Jaller"] = {0x3280, "jaller_default.dds"};
        defaultPatches["Kongu"]  = {0x6B500, "kongu_default.dds"};
        defaultPatches["Hewkii"] = {0x7B580, "hewkii_default.dds"};
        defaultPatches["Hahli"]  = {0x8B600, "hahli_default.dds"};
        defaultPatches["Matoro"] = {0x9B680, "matoro_default.dds"};
        defaultPatches["Nuparu"] = {0xAB700, "nuparu_default.dds"};

        for(auto it = defaultPatches.constBegin(); it != defaultPatches.constEnd(); ++it) {
            DefaultPatch patch = it.value();
            QFile ddsFile(QCoreApplication::applicationDirPath() + "/Defaults/" + patch.ddsFileName);
            if(!ddsFile.open(QIODevice::ReadOnly)) {
                bodyRestored = false;
                QMessageBox::critical(this, "Defaults Error", "Could not find default DDS file: " + patch.ddsFileName);
                break;
            }
            QByteArray ddsData = ddsFile.readAll();
            ddsFile.close();
            nupData.replace(patch.startOffset, ddsData.size(), ddsData);
        }

        if(bodyRestored) {
            if(nupFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                nupFile.write(nupData);
                nupFile.close();
            } else {
                bodyRestored = false;
            }
        }

        QMap<QString, QString> defaultHeads;
        defaultHeads["RED"] = "red_head_5.hgp";
        defaultHeads["BLUE"] = "blue_head_1.hgp";
        defaultHeads["GREEN"] = "green_head_1.hgp";
        defaultHeads["BLACK"] = "black_head_1.hgp";
        defaultHeads["BROWN"] = "brown_head_1.hgp";
        defaultHeads["WHITE"] = "white_head_1.hgp";

        bool allHeadsRestored = true;
        for(auto it = defaultHeads.constBegin(); it != defaultHeads.constEnd(); ++it) {
            QString color = it.key();
            QString headFile = it.value();
            QString sourcePath = QCoreApplication::applicationDirPath() + "/Defaults/" + headFile;
            QString destPath = gameDir + "/faces/level1/" + color.toLower() + "/" + headFile;

            QFile::remove(destPath);
            if(!QFile::copy(sourcePath, destPath)) {
                allHeadsRestored = false;
            }
        }

        if(bodyRestored && allHeadsRestored) {
            QMessageBox::information(this, "Success!", "Game files have been restored to their defaults.");
            isResetPending = false;
            unsavedChangesLabel->setVisible(false);
        } else {
            QMessageBox::critical(this, "Error", "Failed to restore one or more default files. Check the Defaults folder and file permissions.");
        }
        return;
    }

    // --- REGULAR PATCHING LOGIC ---
    QString headFileName = headSelectDropdown->currentData().toString();
    QString bodyDdsFileName = bodySelectDropdown->currentData().toString();

    if(bodyDdsFileName == "__NO_REPLACEMENT__" && headFileName == "__NO_REPLACEMENT__") {
        QMessageBox::information(this, "No Changes", "No new parts were selected to be saved.");
        return;
    }

    // UPDATED: Handle "Apply to All" logic
    if(applyToAllCheckBox->isChecked()) {
        QList<ToaData> allToa;
        allToa.append({"Jaller", "RED", "red_head_5.hgp", 0x3280});
        allToa.append({"Hahli", "BLUE", "blue_head_1.hgp", 0x8B600});
        allToa.append({"Kongu", "GREEN", "green_head_1.hgp", 0x6B500});
        allToa.append({"Nuparu", "BLACK", "black_head_1.hgp", 0xAB700});
        allToa.append({"Hewkii", "BROWN", "brown_head_1.hgp", 0x7B580});
        allToa.append({"Matoro", "WHITE", "white_head_1.hgp", 0x9B680});

        bool allOk = true;

        // --- Body Patching (if selected) ---
        if (bodyDdsFileName != "__NO_REPLACEMENT__") {
            QString nupPath = gameDir + "/toys/toa/toa_materials.nup";
            QFile nupFile(nupPath);
            if (!nupFile.open(QIODevice::ReadOnly)) {
                QMessageBox::critical(this, "File Error", "Could not read: " + nupPath);
                return;
            }
            QByteArray nupData = nupFile.readAll();
            nupFile.close();

            QString ddsPath = QCoreApplication::applicationDirPath() + "/Bodies/" + bodyDdsFileName;
            QFile ddsFile(ddsPath);
            ddsFile.open(QIODevice::ReadOnly);
            QByteArray ddsData = ddsFile.readAll();
            ddsFile.close();

            for(const ToaData& toa : allToa) {
                nupData.replace(toa.bodyOffset, ddsData.size(), ddsData);
            }

            if(!nupFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                allOk = false;
            } else {
                nupFile.write(nupData);
                nupFile.close();
            }
        }

        // --- Head Copying (if selected) ---
        if (headFileName != "__NO_REPLACEMENT__") {
            QString headSource = QCoreApplication::applicationDirPath() + "/Heads/" + headFileName;
            for(const ToaData& toa : allToa) {
                QString destFolder = gameDir + "/faces/level1/" + toa.color.toLower() + "/";
                QString destPath = destFolder + toa.headFile;
                QFile::remove(destPath);
                if (!QFile::copy(headSource, destPath)) {
                    allOk = false;
                }
            }
        }

        if(allOk) {
            QMessageBox::information(this, "Success!", "Your changes have been applied to all six Toa!");
            unsavedChangesLabel->setVisible(false);
        } else {
            QMessageBox::critical(this, "Error", "One or more file operations failed while applying to all Toa.");
        }

    } else {
        // --- SINGLE TOA PATCHING LOGIC ---
        int actionsTaken = 0;
        bool bodyOk = true;
        bool headOk = true;
        QString selectedToaName = toaSelectDropdown->currentText().split(" ")[0];

        if (bodyDdsFileName != "__NO_REPLACEMENT__") {
            actionsTaken++;

            QMap<QString, quint32> toaStartOffsets;
            toaStartOffsets["Jaller"] = 0x3280;
            toaStartOffsets["Hahli"]  = 0x8B600;
            toaStartOffsets["Kongu"]  = 0x6B500;
            toaStartOffsets["Nuparu"] = 0xAB700;
            toaStartOffsets["Hewkii"] = 0x7B580;
            toaStartOffsets["Matoro"] = 0x9B680;

            quint32 startOffset = toaStartOffsets[selectedToaName];
            quint32 availableSize = 65664;

            QString ddsPath = QCoreApplication::applicationDirPath() + "/Bodies/" + bodyDdsFileName;
            QFile ddsFile(ddsPath);
            if (!ddsFile.open(QIODevice::ReadOnly)) {
                QMessageBox::critical(this, "File Error", "Could not open DDS file: " + ddsPath);
                bodyOk = false;
            } else {
                QByteArray ddsData = ddsFile.readAll();
                ddsFile.close();

                if ((quint32)ddsData.size() > availableSize) {
                    QMessageBox::critical(this, "Patcher Error", "The new DDS file is too large for the texture slot.");
                    bodyOk = false;
                } else {
                    QString nupPath = gameDir + "/toys/toa/toa_materials.nup";
                    QFile nupFile(nupPath);
                    if (!nupFile.open(QIODevice::ReadOnly)) {
                        QMessageBox::critical(this, "File Error", "Could not read: " + nupPath);
                        bodyOk = false;
                    } else {
                        QByteArray nupData = nupFile.readAll();
                        nupFile.close();
                        nupData.replace(startOffset, ddsData.size(), ddsData);
                        if (nupFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                            nupFile.write(nupData);
                            nupFile.close();
                        } else {
                            QMessageBox::critical(this, "File Error", "Could not write to: " + nupPath);
                            bodyOk = false;
                        }
                    }
                }
            }
        }

        if (headFileName != "__NO_REPLACEMENT__") {
            actionsTaken++;
            QString headSource = QCoreApplication::applicationDirPath() + "/Heads/" + headFileName;
            QString toaColor;
            if (selectedToaName == "Jaller") toaColor = "RED"; else if (selectedToaName == "Hahli") toaColor = "BLUE";
            else if (selectedToaName == "Kongu") toaColor = "GREEN"; else if (selectedToaName == "Nuparu") toaColor = "BLACK";
            else if (selectedToaName == "Hewkii") toaColor = "BROWN"; else if (selectedToaName == "Matoro") toaColor = "WHITE";

            QString headTargetFolder = gameDir + "/faces/level1/" + toaColor.toLower() + "/";
            QString headDestination;
            if (toaColor == "RED") {
                headDestination = headTargetFolder + toaColor.toLower() + "_head_5.hgp";
            } else {
                headDestination = headTargetFolder + toaColor.toLower() + "_head_1.hgp";
            }

            QFile::remove(headDestination);
            if (!QFile::copy(headSource, headDestination)) {
                headOk = false;
            }
        }

        if (bodyOk && headOk) {
            QMessageBox::information(this, "Success!", "Your changes have been saved successfully!");
            unsavedChangesLabel->setVisible(false);
        } else {
            QMessageBox::critical(this, "Error", "One or more file operations failed. Please check file permissions.");
        }
    }
}


int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    return app.exec();
}
