// The probe hook is installed before React Native loads. Registers RNTesterApp from the synced upstream sources.
import './probe/hook';
import {installProbe} from './probe/probe';
import './upstream/js/RNTesterApp';

installProbe();
