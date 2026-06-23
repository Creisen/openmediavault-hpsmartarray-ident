<?php

namespace Engined\Rpc;

require_once("openmediavault/functions.inc");

class HpSmartArrayIdent extends \OMV\Rpc\ServiceAbstract {
    public function getName() {
        return "HpSmartArrayIdent";
    }

    public function initialize() {
        $this->registerMethod("getList");
        $this->registerMethod("setLed");
    }

    private function validateAdmin($context) {
        $this->validateMethodContext($context, [ "role" => OMV_ROLE_ADMINISTRATOR ]);
    }

    private function findSsacli() {
        foreach (["/usr/sbin/ssacli", "/usr/bin/ssacli", "/usr/sbin/hpssacli", "/usr/bin/hpssacli", "/usr/sbin/hpacucli", "/usr/bin/hpacucli"] as $path) {
            if (is_executable($path)) {
                return $path;
            }
        }
        return trim((string)shell_exec("command -v ssacli 2>/dev/null || command -v hpssacli 2>/dev/null || command -v hpacucli 2>/dev/null"));
    }

    private function runSsacli($args) {
        $bin = $this->findSsacli();
        if ($bin === "") {
            throw new \OMV\Exception("No se encontro ssacli. Instala HP Smart Storage Administrator CLI en el servidor.");
        }

        $cmd = escapeshellarg($bin);
        foreach ($args as $arg) {
            $cmd .= " " . escapeshellarg((string)$arg);
        }

        $output = [];
        $exitCode = 0;
        exec($cmd . " 2>&1", $output, $exitCode);
        if ($exitCode !== 0) {
            throw new \OMV\Exception("ssacli devolvio un error: " . implode("\n", $output));
        }
        return $output;
    }

    private function statusLevel($status) {
        $text = strtolower($status);
        if (preg_match('/failed|failure|predictive|critical|error/', $text)) {
            return "danger";
        }
        if (preg_match('/rebuild|recover|degrad|warning|interim/', $text)) {
            return "warning";
        }
        return "success";
    }

    private function getStateFile() {
        return "/var/lib/openmediavault-hpsmartarray-ident/led-state.json";
    }

    private function readLedStates() {
        $file = $this->getStateFile();
        if (!is_readable($file)) {
            return [];
        }
        $data = json_decode((string)file_get_contents($file), true);
        return is_array($data) ? $data : [];
    }

    private function writeLedState($slot, $kind, $target, $action) {
        $file = $this->getStateFile();
        $dir = dirname($file);
        if (!is_dir($dir)) {
            mkdir($dir, 0755, true);
        }
        $states = $this->readLedStates();
        $states[$this->ledStateKey($slot, $kind, $target)] = [
            "state" => $action,
            "updated" => gmdate("c")
        ];
        file_put_contents($file, json_encode($states, JSON_PRETTY_PRINT));
    }

    private function ledStateKey($slot, $kind, $target) {
        return "{$slot}:{$kind}:{$target}";
    }

    private function getLedStateText($states, $slot, $kind, $target) {
        $key = $this->ledStateKey($slot, $kind, $target);
        if (!array_key_exists($key, $states)) {
            return "Desconocido";
        }
        return ($states[$key]["state"] ?? "off") === "on" ? "Encendido" : "Apagado";
    }

    private function getFilesystemLabels() {
        $labels = [];
        $output = [];
        exec("lsblk -P -o NAME,TYPE,LABEL 2>/dev/null", $output);
        foreach ($output as $line) {
            $item = [];
            if (preg_match_all('/([A-Z]+)="([^"]*)"/', $line, $matches, PREG_SET_ORDER)) {
                foreach ($matches as $match) {
                    $item[$match[1]] = $match[2];
                }
            }
            if (($item["TYPE"] ?? "") === "disk" || ($item["TYPE"] ?? "") === "part") {
                $name = $item["NAME"] ?? "";
                if ($name !== "") {
                    $labels["/dev/{$name}"] = $item["LABEL"] ?? "";
                }
            }
        }
        return $labels;
    }

    private function getLogicalDriveLabels($slot) {
        $labels = [];
        $fsLabels = $this->getFilesystemLabels();
        $detailOutput = $this->runSsacli(["ctrl", "slot={$slot}", "logicaldrive", "all", "show", "detail"]);

        $array = "";
        $logicalDrive = "";
        foreach ($detailOutput as $line) {
            if (preg_match('/Array ([A-Z])/', $line, $match)) {
                $array = $match[1];
            }
            if (preg_match('/Logical Drive: ([0-9]+)/', $line, $match)) {
                $logicalDrive = $match[1];
            }
            if (preg_match('/Disk Name:\s*(\/dev\/[a-zA-Z0-9]+)/', $line, $match)) {
                $device = $match[1];
                $label = $fsLabels[$device] ?? "";
                if ($label === "" && array_key_exists("{$device}1", $fsLabels)) {
                    $label = $fsLabels["{$device}1"];
                }
                if ($label === "") {
                    $label = $device;
                }
                if ($array !== "") {
                    $labels["array:{$array}"] = $label;
                }
                if ($logicalDrive !== "") {
                    $labels["ld:{$logicalDrive}"] = $label;
                }
            }
        }
        return $labels;
    }

    public function getList($params, $context) {
        $this->validateAdmin($context);

        $rows = [];
        $controllers = $this->runSsacli(["ctrl", "all", "show"]);
        $slots = [];
        $ledStates = $this->readLedStates();

        foreach ($controllers as $line) {
            if (preg_match('/Smart Array .* Slot ([0-9]+)/', $line, $match)) {
                $slots[] = $match[1];
            }
        }

        foreach ($slots as $slot) {
            $logicalOutput = $this->runSsacli(["ctrl", "slot={$slot}", "logicaldrive", "all", "show"]);
            $physicalOutput = $this->runSsacli(["ctrl", "slot={$slot}", "physicaldrive", "all", "show"]);
            $logicalLabels = $this->getLogicalDriveLabels($slot);

            $array = "";
            foreach ($logicalOutput as $line) {
                if (preg_match('/Array ([A-Z])/', $line, $match)) {
                    $array = $match[1];
                }
                if (preg_match('/logicaldrive ([0-9]+) \((.*)\)/', $line, $match)) {
                    $status = trim($match[2]);
                    $label = $logicalLabels["ld:{$match[1]}"] ?? ($logicalLabels["array:{$array}"] ?? "");
                    $rows[] = [
                        "id" => "slot{$slot}-array{$array}-ld{$match[1]}",
                        "kind" => "array",
                        "type" => "Array",
                        "slot" => $slot,
                        "array" => $array,
                        "bay" => "",
                        "target" => $array,
                        "name" => "Array {$array}",
                        "label" => $label,
                        "detail" => "Unidad logica {$match[1]}",
                        "status" => $status,
                        "ledState" => $this->getLedStateText($ledStates, $slot, "array", $array),
                        "statusLevel" => $this->statusLevel($status)
                    ];
                }
            }

            $array = "";
            foreach ($physicalOutput as $line) {
                if (preg_match('/Array ([A-Z])/', $line, $match)) {
                    $array = $match[1];
                }
                if (preg_match('/physicaldrive ([^ ]+) \(port .*bay ([0-9]+), ([^,]+), ([^,]+), (.*)\)/', $line, $match)) {
                    $status = trim($match[5]);
                    $label = $logicalLabels["array:{$array}"] ?? "";
                    $rows[] = [
                        "id" => "slot{$slot}-pd{$match[1]}",
                        "kind" => "physicaldrive",
                        "type" => "Disco fisico",
                        "slot" => $slot,
                        "array" => $array,
                        "bay" => $match[2],
                        "target" => $match[1],
                        "name" => "Bahia {$match[2]}",
                        "label" => $label,
                        "detail" => trim("{$match[3]} {$match[4]}"),
                        "status" => $status,
                        "ledState" => $this->getLedStateText($ledStates, $slot, "physicaldrive", $match[1]),
                        "statusLevel" => $this->statusLevel($status)
                    ];
                }
            }
        }

        return [
            "total" => count($rows),
            "data" => $rows
        ];
    }

    public function setLed($params, $context) {
        $this->validateAdmin($context);

        $slot = (string)$params["slot"];
        $kind = (string)$params["kind"];
        $target = (string)$params["target"];
        $action = ((string)$params["action"] === "on") ? "on" : "off";

        if (!preg_match('/^[0-9]+$/', $slot)) {
            throw new \OMV\Exception("Slot invalido.");
        }
        if (!in_array($kind, ["array", "physicaldrive"], true)) {
            throw new \OMV\Exception("Tipo invalido.");
        }
        if ($kind === "array" && !preg_match('/^[A-Z]$/', $target)) {
            throw new \OMV\Exception("Array invalido.");
        }
        if ($kind === "physicaldrive" && !preg_match('/^[0-9A-Z]+:[0-9]+:[0-9]+$/', $target)) {
            throw new \OMV\Exception("Disco invalido.");
        }

        $this->runSsacli(["ctrl", "slot={$slot}", $kind, $target, "modify", "led={$action}"]);
        $this->writeLedState($slot, $kind, $target, $action);
        return TRUE;
    }
}
